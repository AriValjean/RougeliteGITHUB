"""Places the hit bars, Weapon Trail, Combo Window and Cancel Window on melee montages, Release Shot on ranged ones and Holster Weapon on put-aways. Runs INSIDE Unreal, not in a terminal.

Run: in the Cmd box at the bottom of the editor:  py "<project folder>/SourceArt/Scripts/Animations/place_notifies.py"
What to place: notifies.json (same folder). Frames are 60 per second, counted from the start of the montage.
  hits    [first frame, last frame, "MainHand" / "OffHand" / "BothHands" / "RightFoot" / "LeftFoot" (kicks), damage multiplier]   one entry per hit bar, never overlapping
  combo   [first, last]     cancel  [first, last]     (a last frame past the end stops at the end)
          Open the Cancel Window after the Combo Window: walking inside it ends the swing AND the combo. A dash can always cut a swing short.
  trail   [first, last, "MainHand" / "OffHand" / "BothHands"]     the blade trail, over the slash itself
  release [frame, "MainHand" / "OffHand" / "BothHands"]     ranged montages: when the shot leaves and from which hand
  holster frame     put-aways: when the weapon snaps to its holster
  legs    true      UpperBody montages with a stance of their own (the chain throw's lunge): the legs join in while the player stands still
  Leave out what a montage doesn't need.
  replace true = remove the bars, Release Shots and Holster Weapons that are there first, and the trail if the entry has one. Other notifies (sound, burst) stay.
Safe to run again: without "replace", a montage that already has any notify is skipped, never changed. The whole list is checked before anything changes.
Uses unreal.AnimationLibrary (Epic's Python API). Results: Output Log, lines with "place_notifies".
"""
import json, os
import unreal

FPS = 60.0
HERE = os.path.dirname(os.path.abspath(__file__))
LIB = unreal.AnimationLibrary
HANDS = {'MainHand': 'MAIN_HAND', 'OffHand': 'OFF_HAND', 'BothHands': 'BOTH_HANDS',
         'RightFoot': 'RIGHT_FOOT', 'LeftFoot': 'LEFT_FOOT'}
CLASSES = {'hit': '/Game/Animations/AnimationNotifyStates/AnimNS_HitDetection.AnimNS_HitDetection_C',
           'combo': '/Script/PathfinderOtherEarth.AnimNotifyState_ComboWindow',
           'cancel': '/Script/PathfinderOtherEarth.AnimNotifyState_CancelWindow',
           'trail': '/Script/PathfinderOtherEarth.AnimNotifyState_WeaponTrail',
           'release': '/Script/PathfinderOtherEarth.AnimNotify_ReleaseShot',
           'holster': '/Script/PathfinderOtherEarth.AnimNotify_HolsterWeapon'}
STANCE = '/Script/PathfinderOtherEarth.AnimMetaData_FullBodyStance'      # see Core/PlayerAnimInstance.h
TRACKS = {'hit': '1', 'combo': '2', 'cancel': '3', 'trail': '4', 'release': '1', 'holster': '1'}


def bars(spec):
    """(kind, bar) for every bar of one montage."""
    return [('hit', b) for b in spec.get('hits', [])] + [(k, spec[k]) for k in ('trail', 'combo', 'cancel') if k in spec]


def check(path, spec, montage):
    """Everything wrong with one entry of the list."""
    if not isinstance(montage, unreal.AnimMontage):
        return ['%s: not found, or not a montage' % path]
    bad = []
    last = montage.get_play_length() * FPS
    for kind, b in bars(spec):
        if not 0 <= b[0] < b[1] or b[0] >= last:
            bad.append('%s: %s %s does not fit in %.0f frames' % (path, kind, b, last))
    if 'release' in spec:
        frame, hand = spec['release']
        if not 0 < frame < last:
            bad.append('%s: release frame %s does not fit in %.0f frames' % (path, frame, last))
        if hand not in HANDS:
            bad.append('%s: unknown hand %s' % (path, hand))
    if 'holster' in spec and not 0 < spec['holster'] < last:
        bad.append('%s: holster frame %s does not fit in %.0f frames' % (path, spec['holster'], last))
    if 'trail' in spec and spec['trail'][2] not in HANDS:
        bad.append('%s: unknown hand %s' % (path, spec['trail'][2]))
    hits = sorted(spec.get('hits', []), key=lambda h: h[0])
    for a, b in zip(hits, hits[1:]):
        if b[0] <= a[1]:
            bad.append('%s: hit bars %s and %s overlap' % (path, a, b))
    bad += ['%s: unknown hand %s' % (path, h[2]) for h in hits if h[2] not in HANDS]
    return bad


def place(montage, classes, kind, first, last):
    start = first / FPS
    end = min(last / FPS, montage.get_play_length())
    track = TRACKS[kind]
    if not LIB.is_valid_anim_notify_track_name(montage, track):
        LIB.add_animation_notify_track(montage, track)
    state = LIB.add_animation_notify_state_event(montage, track, start, end - start, classes[kind])
    if not state:
        raise RuntimeError('Unreal did not create the %s bar on %s' % (kind, montage.get_name()))
    return state


def place_moment(montage, classes, kind, frame, hand=None):
    """A notify at one frame: Release Shot (with its hand) or Holster Weapon."""
    track = TRACKS[kind]
    if not LIB.is_valid_anim_notify_track_name(montage, track):
        LIB.add_animation_notify_track(montage, track)
    notify = LIB.add_animation_notify_event(montage, track, frame / FPS, classes[kind])
    if not notify:
        raise RuntimeError('Unreal did not create the %s marker on %s' % (kind, montage.get_name()))
    if hand:
        notify.set_editor_property('hand', getattr(unreal.WeaponHand, HANDS[hand]))


def mark_legs(path, montage, stance):
    """Full Body Stance metadata: the legs follow this montage while the player stands still."""
    if LIB.contains_meta_data_of_class(montage, stance):
        return
    LIB.add_meta_data(montage, stance)
    if not LIB.contains_meta_data_of_class(montage, stance):
        raise RuntimeError('Unreal did not add Full Body Stance to ' + path)
    unreal.log('place_notifies: %s marked Full Body Stance, saved: %s' % (path, unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)))


def is_ours(event, classes):
    placed = event.get_editor_property('notify_state_class') or event.get_editor_property('notify')
    return bool(placed) and placed.get_class() in classes.values()


def main():
    with open(os.path.join(HERE, 'notifies.json'), encoding='utf-8') as f:
        todo = json.load(f)
    classes = {k: unreal.load_class(None, p) for k, p in CLASSES.items()}
    montages = {p: unreal.load_asset(p) for p in todo}
    stance = unreal.load_class(None, STANCE)
    bad = ['class not found: ' + CLASSES[k] for k, c in classes.items() if not c] + ([] if stance else ['class not found: ' + STANCE])
    for path, spec in todo.items():
        bad += check(path, spec, montages[path])
    if bad:
        for b in bad:
            unreal.log_error('place_notifies: ' + b)
        unreal.log_error('place_notifies: nothing was changed')
        return
    for path, spec in todo.items():
        montage = montages[path]
        if spec.get('legs'):
            mark_legs(path, montage, stance)
            if set(spec) == {'legs'}:
                continue
        old = LIB.get_animation_notify_events(montage)
        if len(old) and not spec.get('replace'):
            unreal.log('place_notifies: skipped %s, it already has notifies' % path)
            continue
        with unreal.ScopedEditorTransaction('Place melee notifies'):
            montage.modify()
            ours = {k: c for k, c in classes.items() if k != 'trail' or 'trail' in spec}      # a trail placed by hand stays
            for name in {str(e.get_editor_property('notify_name')) for e in old if is_ours(e, ours)}:
                LIB.remove_animation_notify_events_by_name(montage, name)
            left = [e for e in LIB.get_animation_notify_events(montage) if is_ours(e, ours)]
            if left:
                raise RuntimeError('%d old bars could not be removed from %s' % (len(left), path))
            for kind, bar in bars(spec):
                state = place(montage, classes, kind, bar[0], bar[1])
                if kind == 'hit':
                    state.set_editor_property('hand', getattr(unreal.WeaponHand, HANDS[bar[2]]))
                    state.set_editor_property('damage_multiplier', float(bar[3]))
                elif kind == 'trail':
                    state.set_editor_property('hand', getattr(unreal.WeaponHand, HANDS[bar[2]]))
            if 'release' in spec:
                place_moment(montage, classes, 'release', *spec['release'])
            if 'holster' in spec:
                place_moment(montage, classes, 'holster', spec['holster'])
        saved = unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)
        unreal.log('place_notifies: %s done, %d notifies, saved: %s' % (path, len(LIB.get_animation_notify_events(montage)), saved))


main()
