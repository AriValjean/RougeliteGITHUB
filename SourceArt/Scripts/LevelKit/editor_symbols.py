# Puts the real exit symbols (BP_ExitSymbol) over the doorways of a room, and over its merchant.
# Send this whole file as the "script" of
#   unreal-mcp call_tool  toolset editor_toolset.toolsets.programmatic.ProgrammaticToolset  tool execute_tool_script
# Set MAPS first. The maps must be committed or clean: every map is loaded, changed and saved.
#
# ROOMS: per map, a list of (label, what, x, y, z, out yaw, mode[, old actor labels to remove])
#   what   portal index of the exit, or 'Shop' for the merchant (always on)
#   z      start height of the symbol's middle. mode 'over': found from the top of the gate instead
#   out    yaw that points OUT of the arena. The compass needs this
# The exact spot is searched: the first one near the start where nothing cuts into the symbol and the arena can see it.
import json, math

MAPS = ['Forest_ClaudeTest2']
SAVE = True
R = 150.0            # half of DT_GuidanceCPP SymbolSize, plus a little
BP = '/Game/Systems/RoomFlowSystem/BP_ExitSymbol'
FOLDER = 'Gameplay/ExitSymbols'
DIR = '/Game/Levels/Stages/Forest_1/'

ROOMS = {
    'Forest_ClaudeTest2': [('ExitSymbol_A', 0, 3050, 200, 698, 0, 'over'), ('ExitSymbol_B', 1, 400, -3000, 742, -90, 'over')],
    'Forest_BeachClaude': [('ExitSymbol_A', 0, 3100, 800, 282, 0, 'over', ['BO_ExitSymbol_Shore']),
                           ('ExitSymbol_B', 1, 1200, -3100, 417, -90, 'over', ['BO_ExitSymbol_Woods'])],
    'Forest_Start_Claude': [('ExitSymbol_A', 0, 2800, 0, 330, 0, 'over', ['BO_ExitSymbol_FirstFight'])],
    'Forest_Shop_Claude': [('ExitSymbol_A', 0, 1600, 700, 690, 0, 'over'), ('ExitSymbol_B', 1, 700, -1600, 690, -90, 'over'),
                           ('MerchantSymbol', 'Shop', 290, -100, 540, 0, 'keep', ['BO_MerchantSymbol'])],
    'Forest_CaveEntrance_Claude': [('ExitSymbol_A', 0, 3250, 1050, 420, 0, 'keep', ['BO_ExitSymbol_A_Cave']),
                                   ('ExitSymbol_B', 1, 400, -2500, 1095, -90, 'keep', ['BO_ExitSymbol_B_Surface'])],
    'Forest_CaveRoom1_Claude': [('ExitSymbol_A', 0, 0, 2920, 420, 90, 'keep', ['BO_ExitSymbol_A_Lower']),
                                ('ExitSymbol_B', 1, 2820, -1000, 1070, 0, 'keep', ['BO_ExitSymbol_B_Upper'])],
    'Forest_CaveRoom2_Claude': [('ExitSymbol_A', 0, 2800, 600, 422, 0, 'keep', ['BO_ExitSymbol_A_Lower']),
                                ('ExitSymbol_B', 1, 0, -2900, 1072, -90, 'keep', ['BO_ExitSymbol_B_Upper'])],
    'Forest_CaveRoom3_Claude': [('ExitSymbol_A', 0, 1000, -2320, 693, -90, 'keep', ['BO_ExitSymbol_A_Lower']),
                                ('ExitSymbol_B', 1, 200, 2320, 1040, 90, 'keep', ['BO_ExitSymbol_B_Upper'])],
    'Forest_CaveElite_Claude': [('ExitSymbol_A', 0, 2830, 960, 1040, 0, 'keep', ['BO_ExitSymbol_Surface', 'PL_ExitSymbol'])],
    'Forest_CaveShop_Claude': [('ExitSymbol_A', 0, 1300, -700, 562, 0, 'keep', ['BO_ExitSymbol_A_Far']),
                               ('ExitSymbol_B', 1, 700, 1300, 554, 90, 'keep', ['BO_ExitSymbol_B_Right']),
                               ('MerchantSymbol', 'Shop', -15, 30, 320, 0, 'keep', ['BO_ShopkeeperSymbol', 'PL_ShopkeeperSymbol'])],
    'Forest_Lake_Claude': [('ExitSymbol_A', 0, 3500, 1750, 740, 0, 'over', ['BO_ExitSymbol_ForestTrail']),
                           ('ExitSymbol_B', 1, 250, 3500, 1060, 90, 'over', ['BO_ExitSymbol_UpperWoods'])],
    'Forest_Mill_Claude': [('ExitSymbol_A', 0, 1900, 550, 760, 0, 'keep', ['BO_ExitSymbol_Mill']),
                           ('ExitSymbol_B', 1, -800, -2900, 1000, -90, 'over', ['BO_ExitSymbol_Woods']),
                           ('ExitSymbol_C', 2, 1600, 2740, 520, 90, 'over', ['BO_ExitSymbol_Downstream'])],
    'Forest_Marsh_Claude': [('ExitSymbol_A', 0, 3050, -600, 702, 0, 'over'), ('ExitSymbol_B', 1, -600, -3050, 701, -90, 'over'),
                            ('ExitSymbol_C', 2, 600, 3050, 707, 90, 'over')],
    'Forest_Elite_Claude': [('ExitSymbol_A', 0, 3050, -400, 752, 0, 'over'), ('ExitSymbol_B', 1, 200, -3050, 758, -90, 'over'),
                            ('ExitSymbol_C', 2, -200, 3050, 704, 90, 'over')],
}
MERCHANT_SCALE = {'Forest_Shop_Claude': 0.7, 'Forest_CaveShop_Claude': 0.5}

S = 'editor_toolset.toolsets.scene.SceneTools.'
T = 'editor_toolset.toolsets.actor.ActorTools.'
O = 'editor_toolset.toolsets.object.ObjectTools.'
A = 'editor_toolset.toolsets.asset.AssetTools.'


def t(n, **k):
    r = execute_tool(n, json.dumps(k))
    return r.get('returnValue') if isinstance(r, dict) else r


def v(p):
    return {'x': p[0], 'y': p[1], 'z': p[2]}


def hit(a, b):
    """Distance to the first thing between two points, None = free."""
    return t(S + 'trace_world', start=v(a), end=v(b))


def cuts(p, yaw, r, limit=99):
    """How many edges of the picture (it turns toward the camera) are inside something. Stops at limit: can't win anymore."""
    n = 0
    for turn in (0, -40, 40):
        if n >= limit:
            return n
        a = math.radians(yaw + 90 + turn)
        s = (math.cos(a) * r, math.sin(a) * r)
        for dx, dz in ((1, 0), (-1, 0), (1, .9), (-1, .9), (1, -.9), (-1, -.9)):
            n += hit(p, (p[0] + s[0] * dx, p[1] + s[1] * dx, p[2] + dz * r)) is not None
    for dz in (1, -1):
        n += hit(p, (p[0], p[1], p[2] + dz * r)) is not None
    return n


def hidden(p, f, limit=99):
    """From how many of three places in the arena it can't be seen. Stops at limit (counts double, see score)."""
    n = 0
    for back, side in ((800, 0), (1400, 300), (1400, -300)):
        if 2 * n >= limit:
            return n
        x, y = p[0] - f[0] * back - f[1] * side, p[1] - f[1] * back + f[0] * side
        d = hit((x, y, p[2]), (x, y, p[2] - 3000))
        eye = (x, y, p[2] - d + 170 if d is not None else p[2] - 450)
        n += hit(eye, p) is not None
    return n


def labeled(label):
    return [a for a in t(S + 'find_actors', name=label, tag='', collision_channels=[]) if t(T + 'get_label', actor=a) == label]


def run():
    out = {}
    for m in MAPS:
        if t(S + 'get_current_level').split('.')[0] != DIR + m:
            t(S + 'load_level', level_path=DIR + m)
        rows = ROOMS[m]
        for row in rows:
            for label in [row[0]] + (row[7] if len(row) > 7 else []):
                for a in labeled(label):
                    t(S + 'remove_from_scene', actor=a)
        rep = {}
        for row in rows:
            label, what, x, y, z, yaw, mode = row[:7]
            f = (math.cos(math.radians(yaw)), math.sin(math.radians(yaw)))
            scale = MERCHANT_SCALE[m] if what == 'Shop' else 1.0
            r = R * scale
            if what == 'Shop':
                best = (cuts((x, y, z), yaw, r), 0, (x, y, z))
            else:
                back = (60, 120, 180, 240)
                if mode == 'over':
                    top = z + 300
                    d = hit((x, y, top), (x, y, top - 1000))
                    if d is not None:
                        z = max(z, top - d + r + 40)
                    back = (150, 200, 250, 60)
                best = None
                for dz in (0, -40, 40, -80, 80, -120, 120):
                    for b in back:
                        p = (x - f[0] * b, y - f[1] * b, z + dz)
                        score = 99 if best is None else best[0] + 2 * best[1]
                        c = cuts(p, yaw, r, score)
                        if c >= score:
                            continue
                        h = hidden(p, f, score - c)
                        if c + 2 * h < score:
                            best = (c, h, p)
                        if c + h == 0:
                            break
                    if best[0] + best[1] == 0:
                        break
            p = best[2]
            a = t(S + 'add_to_scene_from_asset', asset_path=BP, name=label,
                  xform={'location': v(p), 'rotation': {'pitch': 0, 'yaw': yaw, 'roll': 0}, 'scale': v((scale,) * 3)})
            t(O + 'set_properties', instance=a, values=json.dumps({'FixedSymbol': 'Shop'} if what == 'Shop' else {'PortalIndex': what}))
            t(S + 'set_actor_folder', actor=a, folder_path=FOLDER)
            t(T + 'set_label', actor=a, label=label)
            q = json.loads(t(O + 'get_properties', instance=a, properties=['PortalIndex', 'FixedSymbol']))
            rep[label] = [[round(c) for c in p], 'edges cut %d, hidden from %d of 3' % best[:2], q['PortalIndex'], q['FixedSymbol']]
        if SAVE:
            rep['saved'] = t(A + 'save_assets', asset_paths=[DIR + m])
        out[m] = rep
    return out
