"""Finds everything that uses a piece of C++, so nothing is removed while something still needs it.

READ ONLY: this script never changes the project. Its only output file is a cache in Saved/CodeCleanup (not in Git).
Rider's Find Usages sees C++ only. This also reads every Blueprint, map, animation and data table in Content.

    python SourceArt/Scripts/CodeCleanup/code_users.py check <name or path> [more...]
    python SourceArt/Scripts/CodeCleanup/code_users.py unused
    python SourceArt/Scripts/CodeCleanup/code_users.py broken

check   Who uses this? Takes a class, struct, enum, function or variable name (USkill_Dash, CanCraft), or a file or
        folder inside Source/PathfinderOtherEarth (Crafting, Skills/Skill_Dash). Give everything one feature needs
        in ONE call: users inside that set don't count. Exit code 0 = no users found, 1 = has users or needs a look.
unused  A list of candidates. A candidate is NOT permission to delete: run check on it and ask the user.
broken  Run after a removal: assets that still point at C++ classes, structs, enums or functions that are gone.

Rules and steps: Docs/CodeRemoval.md. Save everything in Unreal first: unsaved changes can't be seen.
"""
import collections
import json
import os
import re
import struct
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
MODULE = "PathfinderOtherEarth"
SCRIPT = "/Script/" + MODULE
SRC = os.path.join(ROOT, "Source", MODULE)
CACHE = os.path.join(ROOT, "Saved", "CodeCleanup", "assets.json")
CACHE_VERSION = 1
# Unreal creates these by itself, so "nobody mentions it" does not mean "it does nothing".
AUTOSTART_BASES = ("Subsystem", "DeveloperSettings", "GameUserSettings")


# ---------------------------------------------------------------- reading .uasset / .umap

def _string(b, o):
    n, = struct.unpack_from("<i", b, o)
    o += 4
    if n >= 0:
        return (b[o:o + n - 1].decode("latin1") if n else ""), o + n
    return b[o:o - 2 * n - 2].decode("utf-16le", "replace"), o - 2 * n


def read_package(path):
    """Returns (all names in the asset, its links to this module's C++ as [kind, owner, name])."""
    with open(path, "rb") as f:
        b = f.read(65536)
        if b[:4] != b"\xc1\x83\x2a\x9e":
            raise ValueError("not an Unreal package")
        legacy, = struct.unpack_from("<i", b, 4)
        o = 8 + (4 if legacy != -4 else 0)
        ue4, = struct.unpack_from("<i", b, o)
        o += 4
        ue5 = 0
        if legacy <= -8:
            ue5, = struct.unpack_from("<i", b, o)
            o += 4
        o += 4
        header = None
        if ue5 >= 1016:
            header, = struct.unpack_from("<i", b, o + 20)
            o += 24
        customs, = struct.unpack_from("<i", b, o)
        o += 4 + customs * 20
        if header is None:
            header, = struct.unpack_from("<i", b, o)
            o += 4
        _, o = _string(b, o)
        o += 4
        count, offset = struct.unpack_from("<ii", b, o)
        o += 8
        if not 0 < count < 5000000 or not 0 < offset < header:
            raise ValueError("unexpected header")
        if len(b) < header:
            b += f.read(header - len(b))
    names, p = [], offset
    for _ in range(count):
        s, p = _string(b, p)
        p += 4
        names.append(s)
    links = []
    if SCRIPT in names:
        if ue5 >= 1008:
            o += 8
        if ue4 >= 516:
            _, o = _string(b, o)
        if ue4 >= 459:
            o += 8
        _, _, icount, ioffset = struct.unpack_from("<iiii", b, o)
        size = 28 + (8 if ue4 >= 520 else 0) + (4 if ue5 >= 1003 else 0)
        rows = []
        for i in range(icount):
            _, _, cn, _, outer, on, num = struct.unpack_from("<iiiiiii", b, ioffset + i * size)
            rows.append((names[cn], outer, names[on] + ("_%d" % (num - 1) if num else "")))
        for kind, outer, name in rows:
            if outer >= 0:
                continue
            _, outer2, owner = rows[-outer - 1]
            if owner == SCRIPT:
                links.append([kind, "", name])
            elif outer2 < 0 and rows[-outer2 - 1][2] == SCRIPT:
                links.append([kind, owner, name])
    return names, links


def load_assets():
    try:
        with open(CACHE, encoding="utf-8") as f:
            old = json.load(f)
        old = old["assets"] if old.get("version") == CACHE_VERSION else {}
    except (OSError, ValueError, KeyError):
        old = {}
    out, fresh = {}, 0
    stack = [os.path.join(ROOT, "Content")]
    while stack:
        with os.scandir(stack.pop()) as it:
            for e in it:
                if e.is_dir():
                    stack.append(e.path)
                    continue
                if not e.name.endswith((".uasset", ".umap")):
                    continue
                st = e.stat()
                rel = os.path.relpath(e.path, ROOT).replace("\\", "/")
                stamp = [int(st.st_mtime), st.st_size]
                rec = old.get(rel)
                if not rec or rec["stamp"] != stamp:
                    fresh += 1
                    try:
                        names, links = read_package(e.path)
                        rec = {"stamp": stamp, "names": names, "links": links}
                    except Exception:  # old or unusual file: fall back to every readable piece of text in it
                        with open(e.path, "rb") as f:
                            text = [t.decode() for t in re.findall(rb"[ -~]{3,}", f.read())]
                        rec = {"stamp": stamp, "names": text, "links": [], "text": True}
                out[rel] = rec
    os.makedirs(os.path.dirname(CACHE), exist_ok=True)
    if fresh or len(out) != len(old):
        with open(CACHE + ".tmp", "w", encoding="utf-8") as f:
            json.dump({"version": CACHE_VERSION, "assets": out}, f)
        os.replace(CACHE + ".tmp", CACHE)
    return out


class Assets:
    def __init__(self, cpp_text, config_text):
        self.rec = load_assets()
        self.key = {self.package(p).lower(): p for p in self.rec}
        self.names = {p: set(r["names"]) for p, r in self.rec.items()}
        self.uses = collections.defaultdict(set)
        maps = [k for k, p in self.key.items() if p.endswith(".umap")]
        for k, p in self.key.items():
            for n in self.names[p]:
                if n.startswith("/Game/"):
                    t = n.split(".")[0].split(":")[0].lower()
                    if t != k and t in self.key:
                        self.uses[k].add(t)
            if k.startswith("/game/__external"):  # actors a map stores in their own files
                tail = "/game/" + k.split("/", 3)[3]
                for m in maps:
                    if tail.startswith(m + "/"):
                        self.uses[m].add(k)
        roots = set()
        for text in (cpp_text, config_text):
            for g in re.findall(r"/Game/[\w /\-]+", text):
                if g.strip().lower() in self.key:
                    roots.add(g.strip().lower())
        self.live = self.reach(roots, self.uses)
        back = collections.defaultdict(set)
        for a, bs in self.uses.items():
            for b in bs:
                back[b].add(a)
        direct = {k for k, p in self.key.items() if any(MODULE in n for n in self.names[p])}
        # A map can store a C++ variable's value while naming only the Blueprint, so indirect users count too.
        self.connected = self.reach(direct, back)

    @staticmethod
    def package(path):
        return "/Game/" + path[len("Content/"):].rsplit(".", 1)[0]

    @staticmethod
    def reach(start, edges):
        seen, stack = set(), list(start)
        while stack:
            x = stack.pop()
            if x not in seen:
                seen.add(x)
                stack += edges.get(x, ())
        return seen

    def users(self, wanted):
        found = []
        for k in self.connected:
            p = self.key[k]
            hit = wanted & self.names[p]
            if not hit and self.rec[p].get("text"):
                hit = {w for w in wanted if any(w in t for t in self.names[p])}
            if hit:
                found.append((k not in self.live, p, sorted(hit)))
        return sorted(found)


# ---------------------------------------------------------------- reading the C++

def strip_comments(s):
    pattern = r'"(?:\\.|[^"\\\n])*"|//[^\n]*|/\*.*?\*/'
    return re.sub(pattern, lambda m: m.group() if m.group()[0] == '"' else "\n" * m.group().count("\n"), s, flags=re.S)


ARGS = r"\((?:[^()\"]|\"(?:\\.|[^\"\\])*\"|\((?:[^()\"]|\"(?:\\.|[^\"\\])*\"|\([^()]*\))*\))*\)"
TYPE = re.compile(r"\b(UCLASS|USTRUCT|UENUM|UINTERFACE)\s*" + ARGS +
                  r"\s*(?:class|struct|enum\s+class|enum|namespace)\s+(?:alignas\([^)]*\)\s*)?(?:\w+_API\s+)?(\w+)"
                  r"(?:\s+final)?\s*(?::\s*(?:public\s+)?(\w+))?")
PLAIN = re.compile(r"^[ \t]*(?:class|struct|enum\s+class|namespace)\s+(?:\w+_API\s+)?(\w+)(?:\s+final)?\s*(?::[^;{]*)?\{", re.M)
FUNCTION = re.compile(r"\bUFUNCTION\s*" + ARGS + r"\s*([^;{(]*?)\b(\w+)\s*\(")
PROPERTY = re.compile(r"\bUPROPERTY\s*" + ARGS + r"\s*([^;={]*?)\b(\w+)\s*(?::\s*\d+\s*)?(?:=|;|\{|\[)")
DELEGATE = re.compile(r"\bDECLARE_\w*DELEGATE\w*\s*\(\s*(\w+)")


class Type:
    def __init__(self, kind, name, base, unit):
        self.kind, self.name, self.base, self.unit = kind, name, base, unit
        # Assets store classes and structs without the U/A/F prefix, enums with their E.
        self.asset_name = (name if kind in ("UENUM", "plain") else
                           name[1:] + "__DelegateSignature" if kind == "delegate" else name[1:])


class Code:
    def __init__(self):
        self.raw, self.text = {}, {}
        for d, _, files in os.walk(SRC):
            for f in files:
                if f.endswith((".h", ".cpp")):
                    rel = os.path.relpath(os.path.join(d, f), SRC).replace("\\", "/")
                    with open(os.path.join(d, f), encoding="utf-8-sig", errors="replace") as h:
                        self.raw[rel] = h.read().replace("\r\n", "\n")
                    self.text[rel] = strip_comments(self.raw[rel])
        self.types, self.members, self.functions = {}, collections.defaultdict(set), collections.defaultdict(set)
        for rel, s in self.text.items():
            unit = rel.rsplit(".", 1)[0]
            if rel.endswith(".h"):
                spots = []
                for m in TYPE.finditer(s):
                    self.types[m[2]] = Type(m[1], m[2], m[3] or "", unit)
                    spots.append((m.start(), m[2]))
                for m in PLAIN.finditer(s):
                    if m[1] not in self.types:
                        self.types[m[1]] = Type("plain", m[1], "", unit)
                for pattern in (FUNCTION, PROPERTY):
                    for m in pattern.finditer(s):
                        owner = [t for at, t in spots if at < m.start()]
                        self.members[m[2]].add(owner[-1] if owner else "?")
                        if pattern is FUNCTION:
                            self.functions[m[2]].add((owner[-1] if owner else "?", rel))
                for m in DELEGATE.finditer(s):
                    self.types.setdefault(m[1], Type("delegate", m[1], "", unit))
        cfg = os.path.join(ROOT, "Config")
        self.config = {}
        for f in sorted(os.listdir(cfg)):
            if f.endswith(".ini"):
                with open(os.path.join(cfg, f), encoding="utf-8-sig", errors="replace") as h:
                    self.config[f] = h.read()
        self.saved = self._saved_types()

    def _saved_types(self):
        """Types that end up in the player's save file."""
        found = {n for n, t in self.types.items() if t.base == "USaveGame"}
        grew = True
        while grew:
            grew = False
            for n in list(found):
                t = self.types[n]
                body = self.text.get(t.unit + ".h", "")
                at = re.search(r"(?:class|struct)\s+(?:\w+_API\s+)?%s\b[^;]*?\{" % n, body)
                if not at:
                    continue
                end = body.find("\n};", at.end())
                for m in PROPERTY.finditer(body[at.end():end]):
                    for w in re.findall(r"\w+", m[1]):
                        if w in self.types and w not in found:
                            found.add(w)
                            grew = True
        return found

    def lines(self, words, skip_units):
        pattern = re.compile(r"\b(?:%s)\b" % "|".join(sorted(map(re.escape, words), key=len, reverse=True)))
        for rel in sorted(self.text):
            if rel.rsplit(".", 1)[0] in skip_units:
                continue
            raw = self.raw[rel].split("\n")
            for i, line in enumerate(self.text[rel].split("\n")):
                if pattern.search(line):
                    yield rel, i + 1, raw[i].strip()

    def autostart(self, unit):
        why = []
        for t in self.types.values():
            if t.unit == unit and any(t.base.endswith(b) for b in AUTOSTART_BASES):
                why.append("%s is a %s: Unreal starts it by itself" % (t.name, t.base))
        for ext in (".h", ".cpp"):
            s = self.text.get(unit + ext, "")
            for m in re.finditer(r"FAutoConsole\w+\s+\w+\s*\(\s*TEXT\(\"([^\"]+)\"", s):
                why.append("console command " + m[1])
        return why


# ---------------------------------------------------------------- commands

def shorten(items, limit=40):
    for x in items[:limit]:
        print("   " + x)
    if len(items) > limit:
        print("   ... and %d more" % (len(items) - limit))


def check(code, assets, targets):
    units, words, wanted, unknown = set(), set(), set(), []
    all_units = {r.rsplit(".", 1)[0] for r in code.text}
    single = []
    for raw in targets:
        t = raw.replace("\\", "/").strip("/")
        t = re.sub(r"^(?:.*?Source/)?%s/" % MODULE, "", t)
        stem = re.sub(r"\.(h|cpp)$", "", t)
        hit = {u for u in all_units if u.lower() == stem.lower() or u.lower().startswith(stem.lower() + "/")
               or u.lower().endswith("/" + stem.lower())}
        if hit:
            units |= hit
            continue
        name = t.split("::")[-1]
        typed = next((x for x in (name, "U" + name, "A" + name, "F" + name, "E" + name) if x in code.types), None)
        if typed or name in code.members or any(re.search(r"\b%s\b" % re.escape(name), s) for s in code.text.values()):
            single.append(typed or name)
        else:
            unknown.append(raw)
    if unknown:
        print("NOT FOUND in Source: " + ", ".join(unknown) + "\nCheck the spelling. Nothing was judged.")
        return 1

    whole = {n: t for n, t in code.types.items() if t.unit in units}
    words |= set(whole)
    for t in whole.values():
        wanted |= {t.asset_name, "Default__" + t.asset_name}
    words |= set(single)
    for n in single:
        if n in code.types:
            wanted |= {code.types[n].asset_name, "Default__" + code.types[n].asset_name}
        else:
            wanted.add(n)
    base = {re.sub(r"_\d+$", "", w) for w in wanted}  # Unreal stores Name_12 as Name + 12
    print("CHECKING: " + ", ".join(sorted(units) + single))
    if units:
        print("Types inside: " + (", ".join(sorted(whole)) or "none"))

    def is_own(name, rel, line):
        """True for the lines that ARE the thing (declaration, definition), False for lines that use it."""
        n = re.escape(name)
        if name in code.types:
            if code.types[name].unit != rel.rsplit(".", 1)[0]:
                return False
            rest = re.sub(r"\b%s::" % n, "", line)
            return not re.search(r"\b%s\b" % n, rest) or bool(
                re.search(r"\b(?:class|struct|enum|namespace)\b[^;]*\b%s\b[^;]*$|\bDECLARE_\w+\(\s*%s\b" % (n, n), rest))
        if rel.endswith(".h") and any(f == rel for _, f in code.functions.get(name, ())):
            return bool(re.search(r"[\w>&*]\s+[&*]*%s\s*\(" % n, line)) and not re.search(r"\breturn\s+%s\b" % n, line)
        return bool(re.search(r"^[\w:<>,&*\s]*\b\w+::%s(?:_Implementation)?\s*\([^;]*$" % n, line))

    declared, users, tests = [], [], []
    if words:
        for rel, n, line in code.lines(words, units):
            text = "%s:%d  %s" % (rel, n, line[:120])
            hits = [w for w in words if re.search(r"\b%s\b" % re.escape(w), line)]
            own = bool(hits) and all(w in single and is_own(w, rel, line) for w in hits)
            (tests if rel.startswith("Tests/") else declared if own else users).append(text)
    headers = {u + ".h" for u in units}
    for rel, s in sorted(code.text.items()):
        if rel.rsplit(".", 1)[0] not in units:
            for m in re.finditer(r'#include\s+"([^"]+)"', s):
                if any(h == m[1] or h.endswith("/" + m[1]) or m[1].endswith("/" + h) for h in headers):
                    (tests if rel.startswith("Tests/") else users).append("%s  #include \"%s\"" % (rel, m[1]))
    found = assets.users(wanted | base)
    configs = ["%s:%d  %s" % (f, i + 1, line.strip()[:120]) for f, s in code.config.items()
               for i, line in enumerate(s.split("\n"))
               if any(re.search(r"\b%s\b" % re.escape(w), line) for w in wanted)]
    notes = []
    for u in sorted(units | {code.types[n].unit for n in single if n in code.types}):
        notes += code.autostart(u)
    names = set(whole) | {n for n in single if n in code.types}
    kept = sorted(names & code.saved) + sorted("%s (in %s)" % (n, o) for n in single if n not in code.types
                                               for o in code.members.get(n, ()) if o in code.saved)
    notes += ["%s is written to the player's save file: old saves must still load" % n for n in kept]

    def section(title, items):
        print("\n%s: %d" % (title, len(items)))
        shorten(items)

    section("C++ THAT USES IT", users)
    section("BLUEPRINTS, MAPS, TABLES THAT USE IT",
            ["%s%s  (%s)" % (p, "  [LEFTOVER: the game never reaches this asset]" if dead else "", ", ".join(h[:4]))
             for dead, p, h in found])
    section("CONFIG LINES", configs)
    section("AUTOMATIC TESTS", tests)
    if declared:
        section("ITS OWN CODE (goes with it)", declared)
    section("LOOK AT THESE BY HAND", notes)
    print()
    if users or found:
        print("RESULT: HAS USERS. Don't remove it yet. Deal with every line above first, then check again.")
        return 1
    if configs or tests or notes:
        print("RESULT: NO GAME USERS FOUND, but config, tests or by-hand items above need a decision first.")
        return 1
    print("RESULT: NO USERS FOUND. It can go on the removal list; the user still decides.")
    return 0


def unused(code, assets):
    units = {r.rsplit(".", 1)[0] for r in code.text if not r.startswith("Tests/")} - {MODULE}
    by_word = {n: t.unit for n, t in code.types.items()}
    word = re.compile(r"\w+")
    edges = collections.defaultdict(set)
    known = set(by_word.values())
    for rel, s in code.text.items():
        u = rel.rsplit(".", 1)[0]
        for w in set(word.findall(s)):
            if by_word.get(w, u) != u:
                edges[u].add(by_word[w])
        for m in re.finditer(r'#include\s+"([^"]+)\.h"', s):  # files without any type: the include is the only trace
            for v in units - known:
                if v == m[1] or v.endswith("/" + m[1]):
                    edges[u].add(v)
    live_names, any_names = set(), set()
    for k in assets.connected:
        n = assets.names[assets.key[k]]
        any_names |= n
        if k in assets.live:
            live_names |= n
    config = "\n".join(code.config.values())
    start_live, start_any = set(), set()
    for t in code.types.values():
        if t.kind == "plain":
            continue
        if t.asset_name in live_names or re.search(r"\b%s\b" % t.asset_name, config):
            start_live.add(t.unit)
        if t.asset_name in any_names:
            start_any.add(t.unit)
    auto = {u for u in units if code.autostart(u)}
    live = Assets.reach(start_live | auto, edges)
    any_use = Assets.reach(start_live | auto | start_any, edges)
    print("C++ FILES NOTHING USES:")
    shorten(sorted(units - any_use) or ["none"])
    print("\nC++ FILES ONLY USED BY LEFTOVER ASSETS (assets the game never reaches):")
    shorten(sorted((units & any_use) - live) or ["none"])
    print("\nFUNCTIONS WITH NO CALLER IN C++, BLUEPRINTS OR TESTS (weaker hint: some are kept for later):")
    counts = collections.Counter()
    for s in code.text.values():
        counts.update(word.findall(s))
    rows = []
    for name, places in code.functions.items():
        if name in any_names:
            continue
        own = 0
        for owner, rel in places:
            own += 1 + len(re.findall(r"\b%s::%s\s*\(" % (owner, name), code.text.get(rel[:-2] + ".cpp", "")))
        if counts[name] <= own:
            rows += ["%s::%s" % (o, name) for o, _ in places]
    shorten(sorted(rows) or ["none"], 200)
    print("\nCandidates only. Run check on each one, and ask the user before anything is removed.")
    return 0


def broken(code, assets):
    have = {t.asset_name for t in code.types.values() if t.kind not in ("plain", "delegate")}
    text = "\n".join(code.text.values())
    redirected = "\n".join(code.config.values())
    bad = []
    for p, r in sorted(assets.rec.items()):
        for kind, owner, name in r["links"]:
            name = name.replace("__DelegateSignature", "")  # delegates are FOnThing in C++, OnThing__DelegateSignature here
            top = (owner or name).replace("Default__", "")
            if kind == "Package" or re.search(r'OldName="[^"]*\b%s\b' % re.escape(top), redirected):
                continue
            gone = top if top not in have and not re.search(r"\b\w?%s\b" % re.escape(top), text) else None
            if not gone and kind == "Function" and not re.search(r"\bF?%s\b" % re.escape(name), text):
                gone = "%s.%s" % (owner, name)
            if gone:
                left = "" if assets.package(p).lower() in assets.live else "  [LEFTOVER]"
                bad.append("%s%s  -> missing %s" % (p, left, gone))
    bad = sorted(set(bad))
    print("ASSETS POINTING AT C++ THAT DOESN'T EXIST: %d" % len(bad))
    shorten(bad, 200)
    print("\nThis sees missing classes, structs, enums and functions. Missing variables only show when Blueprints are compiled.")
    return 1 if bad else 0


def main(argv):
    if len(argv) < 2 or argv[1] not in ("check", "unused", "broken") or (argv[1] == "check" and len(argv) < 3):
        print(__doc__)
        return 2
    code = Code()
    assets = Assets("\n".join(code.raw.values()), "\n".join(code.config.values()))
    unread = sum(1 for r in assets.rec.values() if r.get("text"))
    print("Read %d C++ files and %d assets (%d old ones by plain text search).\n" % (len(code.text), len(assets.rec), unread))
    if argv[1] == "check":
        return check(code, assets, argv[2:])
    return unused(code, assets) if argv[1] == "unused" else broken(code, assets)


if __name__ == "__main__":
    sys.exit(main(sys.argv))
