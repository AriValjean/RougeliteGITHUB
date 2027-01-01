# Art test scene. Send this whole file as the script of the MCP ProgrammaticToolset (execute_tool_script).
# Open L_ArtTest_<MOOD> first and set MOOD. Safe to run again: it replaces what it placed before.
# Needs Saved/ArtTest/layout.json (layout.write() in Blender).
# Outlines come from UOutlineSubsystem (C++) while playing, not from this map, so the editor viewport shows none.
import json
MOOD = 'Night'
SV = 'C:/Users/ariva/Documents/Unreal Projects/testbackupfolder/RougeLiteProject/Saved/ArtTest/'
A = 'editor_toolset.toolsets.asset.AssetTools.'
O = 'editor_toolset.toolsets.object.ObjectTools.'
S = 'editor_toolset.toolsets.scene.SceneTools.'
T = 'editor_toolset.toolsets.actor.ActorTools.'
F = '/Game/Environment/Forest/Meshes/'; L = '/Game/Levels/ArtTest/Meshes/'
ME = '/Game/Materials/Environment/' + MOOD + '/MI_' + MOOD + '_'
CH = '/Game/Materials/Characters/'
LOOK = {
    'Day': dict(sun=7.0, sunc=(255, 226, 184), sky=2.3, fog=(.45, .50, .85), dens=.012, ev=-.35, bloom=.35, shadow=(.92, 1.0, 1.28, 1.05)),
    'Night': dict(sun=3.0, sunc=(150, 178, 255), sky=2.6, fog=(.05, .10, .38), dens=.018, ev=.25, bloom=.8, shadow=(.92, .98, 1.15, 1.08)),
}[MOOD]
err = []


def ex(t, a):
    r = execute_tool(t, json.dumps(a))
    return r.get('returnValue') if isinstance(r, dict) else r


def ref(p):
    return {'refPath': p + '.' + p.split('/')[-1]}


def sp(i, v):
    for k, x in v.items():
        try:
            ex(O + 'set_properties', {'instance': i, 'values': json.dumps({k: x})})
        except Exception as e:
            err.append([k, str(e)[-250:]])


def xf(x, y, z, yaw=0, s=(1, 1, 1), pitch=0):
    return {'location': {'x': x, 'y': y, 'z': z}, 'rotation': {'pitch': pitch, 'yaw': yaw, 'roll': 0}, 'scale': {'x': s[0], 'y': s[1], 'z': s[2]}}


def mats(m):
    if 'Rock' in m or 'Cliff' in m: k = ['Rock']
    elif 'Tree' in m: k = ['Trunk', 'Leaves' if MOOD == 'Day' else ('Leaves_Blue' if 'Tree_A' in m else 'Leaves_Violet')]
    elif 'Ribs' in m: k = ['Bone']
    elif 'Stones' in m: k = ['PathStone']
    elif 'Meadow' in m: k = ['Grass', 'Flower']
    elif 'Ground' in m: k = ['Ground']
    else: k = ['Sky']
    return [ref(ME + x) for x in k]


def put(path, name, x, folder, cls=False):
    k = {'actor_type': {'refPath': path}} if cls else {'asset_path': path}
    a = ex(S + ('add_to_scene_from_class' if cls else 'add_to_scene_from_asset'), dict(k, name=name, xform=x))
    ex(S + 'set_actor_folder', {'actor': a, 'folder_path': folder}); return a


def comp(a, c):
    return ex(T + 'get_components', {'actor': a, 'component_type': {'refPath': '/Script/Engine.' + c}})[0]


def run():
    lv = ex(S + 'get_current_level', {})
    if 'L_ArtTest_' + MOOD not in lv: return {'wrong level': lv}
    lay = json.loads(ex(A + 'read_file', {'file_path': SV + 'layout.json'})); have = ex(S + 'get_folders', {})
    for fo in ('Lighting', 'Scene', 'Scene/Trees', 'Scene/Rocks', 'Scene/Cliffs', 'Characters', 'LineZones'):
        if fo in have:
            for a in ex(S + 'get_actors_in_folder', {'folder_path': fo, 'recursive': False}): ex(S + 'remove_from_scene', {'actor': a})
    for m in ['SM_ArtTest_Ground', 'SM_ArtTest_PathStones'] + ['SM_ArtTest_Meadow_%d' % i for i in range(4)]:
        sp(comp(put(L + m, m, xf(0, 0, 0), 'Scene'), 'StaticMeshComponent'), {'overrideMaterials': mats(m)})
    for i, p in enumerate(lay['place']):
        m = p['mesh']; fo = 'Scene' if 'Ribs' in m else 'Scene/' + ('Trees' if 'Tree' in m else 'Rocks' if 'Rock' in m else 'Cliffs')
        sp(comp(put(F + m, m + '_%02d' % i, xf(p['x'], p['y'], p['z'], p['yaw'], (p['s'],) * 3), fo), 'StaticMeshComponent'), {'overrideMaterials': mats(m)})
    s = lay['marks']['start']; put('/Script/Engine.PlayerStart', 'PlayerStart', xf(s[0], s[1], s[2] + 110), 'Scene', True)
    # light and sky
    sky = put('/Engine/BasicShapes/Sphere', 'SkyDome', xf(0, 0, 0, 0, (6000,) * 3), 'Lighting')
    sp(comp(sky, 'StaticMeshComponent'), {'overrideMaterials': mats('Sky'), 'castShadow': False, 'bAffectDynamicIndirectLighting': False, 'bAffectDistanceFieldLighting': False, 'bVisibleInRayTracing': False})
    c = comp(sky, 'StaticMeshComponent')                    # no collision, or the player is pushed out of the ball
    bi = json.loads(ex(O + 'get_properties', {'instance': c, 'properties': ['BodyInstance']}))['BodyInstance']
    bi['collisionProfileName'] = 'NoCollision'; bi['collisionEnabled'] = 'NoCollision'
    sp(c, {'bUseDefaultCollision': False, 'BodyInstance': bi})
    for q in ('SM_ArtTest_Meadow', 'SM_Forest_Tree'):       # wind must not redraw every shadow each frame
        for a in ex(S + 'find_actors', {'name': q, 'tag': '', 'collision_channels': []}):
            sp(comp(a, 'StaticMeshComponent'), {'shadowCacheInvalidationBehavior': 'Static', 'worldPositionOffsetDisableDistance': 3500})
    a = put('/Script/Engine.DirectionalLight', 'Sun', xf(0, 0, 4000, -40, (1, 1, 1), -42), 'Lighting', True); c = LOOK['sunc']
    sp(comp(a, 'DirectionalLightComponent'), {'mobility': 'Movable', 'intensity': LOOK['sun'], 'lightColor': {'r': c[0] / 255, 'g': c[1] / 255, 'b': c[2] / 255, 'a': 1}, 'lightSourceAngle': 1.2, 'indirectLightingIntensity': 1.3})
    a = put('/Script/Engine.SkyLight', 'SkyLight', xf(0, 200, 4000), 'Lighting', True)
    sp(comp(a, 'SkyLightComponent'), {'mobility': 'Movable', 'bRealTimeCapture': True, 'intensity': LOOK['sky']})
    a = put('/Script/Engine.ExponentialHeightFog', 'Fog', xf(0, 0, 0), 'Lighting', True); c = LOOK['fog']
    sp(comp(a, 'ExponentialHeightFogComponent'), {'fogDensity': LOOK['dens'], 'fogHeightFalloff': .12, 'fogInscatteringLuminance': {'r': c[0], 'g': c[1], 'b': c[2], 'a': 1}, 'startDistance': 1800, 'fogMaxOpacity': .75})
    pv = put('/Script/Engine.PostProcessVolume', 'Look', xf(0, 0, 4000), 'Lighting', True); c = LOOK['shadow']
    sp(pv, {'bUnbound': True, 'priority': 0, 'settings': {
        'bOverride_AutoExposureMethod': True, 'autoExposureMethod': 'AEM_Manual', 'bOverride_AutoExposureApplyPhysicalCameraExposure': True, 'autoExposureApplyPhysicalCameraExposure': False,
        'bOverride_AutoExposureBias': True, 'autoExposureBias': LOOK['ev'], 'bOverride_BloomIntensity': True, 'bloomIntensity': LOOK['bloom'], 'bOverride_VignetteIntensity': True, 'vignetteIntensity': .2,
        'bOverride_ColorSaturation': True, 'colorSaturation': {'x': 1.12, 'y': 1.12, 'z': 1.12, 'w': 1}, 'bOverride_ColorContrast': True, 'colorContrast': {'x': 1.04, 'y': 1.04, 'z': 1.04, 'w': 1},
        'bOverride_ColorGainShadows': True, 'colorGainShadows': dict(zip('xyzw', c)), 'bOverride_MotionBlurAmount': True, 'motionBlurAmount': .15, 'bOverride_FilmGrainIntensity': True, 'filmGrainIntensity': 0}})
    # characters: left = toon, right = standard
    zs = []

    def ground(x, y):
        d = ex(S + 'trace_world', {'start': {'x': x, 'y': y, 'z': 500}, 'end': {'x': x, 'y': y, 'z': -500}})
        zs.append(d); return 500 - d if d is not None else 0
    for g, (hx, hy, ex_, ey) in enumerate(((-1250, 285, -900, 290), (1950, -165, 2300, -60), (3150, 200, 3500, 330))):
        for nm, x, y, ms, st in (('Toon', hx, hy - 65, [CH + 'MI_Char_Toon_01', CH + 'MI_Char_Toon_02'], 1), ('Standard', hx, hy + 65, [CH + 'MI_Char_Standard_01', CH + 'MI_Char_Standard_02'], 1), ('Enemy', ex_, ey, ['/Game/Characters/Enemies/Forest/Materials/MI_Enemy_Melee'] * 2, 2)):
            a = put('/Game/Characters/Playable_Characters/Meshes/SKM_Quinn', '%s_%d' % (nm, g + 1), xf(x, y, ground(x, y), 90), 'Characters')
            sp(comp(a, 'SkeletalMeshComponent'), {'overrideMaterials': [ref(k) for k in ms], 'bRenderCustomDepth': True, 'customDepthStencilValue': st, 'animationMode': 'AnimationSingleNode',
                                                 'animationData': {'animToPlay': ref('/Game/Characters/Playable_Characters/Anims/Unarmed/MM_Idle'), 'bSavedLooping': True, 'bSavedPlaying': True}})
    for q, x, y, z in (('Base', -1010, 80, -6), ('Lid', -982, 64, 42.5)):
        a = put('/Game/AI_Generated/Props/Chests/SM_Chest_Basic_' + q, 'Chest_' + q, xf(x, y, z, 150), 'Characters')
        sp(comp(a, 'StaticMeshComponent'), {'bRenderCustomDepth': True, 'customDepthStencilValue': 3})
    return {'err': err, 'ground': zs, 'save': ex(A + 'save_assets', {'asset_paths': [lv]})}
