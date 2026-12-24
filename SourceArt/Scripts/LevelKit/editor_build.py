# LevelKit editor build: send this whole file as the "script" of
#   unreal-mcp call_tool  toolset editor_toolset.toolsets.programmatic.ProgrammaticToolset  tool execute_tool_script
# The room's map must be open in the editor. Set MAP and STEPS below before sending.
# Reads Saved/LevelKit/<MAP>.json, written by "build.py <Map> ground".
#
# Steps (run in this order):
#   ground   import T_<Prefix>_Ground, make M_Blockout_<Prefix>Ground (copy of the Beach one) and put it on the Landscape
#            (once per room, after the user imported the heightmap)
#   meshes   (re)import every SM_<Prefix>_* FBX with vertex colors, vertex color material, collision, place at 0,0,0
#   walls    invisible wall strip: blocks Pawn only, hidden
#   trees    remove and re-place the forest trees from Rooms/<Map>/trees.json
#   actors   spawn points, player start, room director, portals (position, label), nav mesh bounds
#   symbols  BP_ExitSymbol over each exit doorway (look at them afterwards: a tree or branch may be in the way)
#   sight    traces from the player start eye to the room's SIGHTLINES targets (walls turned off meanwhile)
#   save     save every dirty asset and the level
import json, math

MAP = 'Forest_ClaudeTest2'
STEPS = ['meshes', 'walls', 'trees', 'actors', 'symbols', 'sight', 'save']
ONLY_MESHES = []          # short names, e.g. ['Cliffs', 'Bushes']; empty = all

ROOT = 'C:/Users/ariva/Documents/Unreal Projects/testbackupfolder/RougeLiteProject/'
O = 'editor_toolset.toolsets.object.ObjectTools.'
M = 'editor_toolset.toolsets.static_mesh.StaticMeshTools.'
S = 'editor_toolset.toolsets.scene.SceneTools.'
A = 'editor_toolset.toolsets.asset.AssetTools.'
T = 'editor_toolset.toolsets.actor.ActorTools.'
TX = 'editor_toolset.toolsets.texture.TextureTools.'
MT = 'editor_toolset.toolsets.material.MaterialTools.'
VC = {'refPath': '/Game/Blockout/Materials/M_Blockout_VertexColor.M_Blockout_VertexColor'}
WALL_IGNORE = ['WorldStatic', 'WorldDynamic', 'Visibility', 'Camera', 'PhysicsBody', 'Vehicle', 'Destructible', 'EnemyAttack']


def ex(t, a):
    return execute_tool(t, json.dumps(a))


def rv(t, a):
    r = ex(t, a)
    if not isinstance(r, dict) or 'returnValue' not in r:
        raise Exception('%s failed: %s' % (t.split('.')[-1], str(r)[:300]))
    return r['returnValue']


def xf(x, y, z, yaw=0.0, s=None):
    d = {'location': {'x': x * 100, 'y': y * 100, 'z': z * 100}, 'rotation': {'pitch': 0, 'yaw': yaw, 'roll': 0}}
    if s:
        d['scale'] = {'x': s[0], 'y': s[1], 'z': s[2]}
    return d


def actors_labeled(label):
    out = []
    for a in rv(S + 'find_actors', {'name': label, 'tag': '', 'collision_channels': []}):
        if rv(T + 'get_label', {'actor': a}) == label:
            out.append(a)
    return out


def comp(a):
    return {'refPath': a['refPath'] + '.StaticMeshComponent0'}


def body(c):
    return json.loads(rv(O + 'get_properties', {'instance': c, 'properties': ['BodyInstance']}))['BodyInstance']


def run():
    man = json.loads(rv(A + 'read_file', {'file_path': ROOT + 'Saved/LevelKit/' + MAP + '.json'}))
    P = man['level_object'] + ':PersistentLevel.'
    act = lambda n: {'refPath': P + n}
    ac = man['actors']
    try:
        rv(T + 'get_label', {'actor': act(ac['player_start'])})
    except Exception:
        return {'error': 'open %s in the editor first (no %s found)' % (man['level'], ac['player_start'])}
    out = {}

    if 'ground' in STEPS:
        pre = man['prefix']
        tex = man['asset_folder'] + '/T_%s_Ground' % pre
        if rv(A + 'exists', {'path': tex}):
            rv(A + 'delete', {'path': tex})
        rv(TX + 'import_file', {'folder_path': man['asset_folder'], 'asset_name': 'T_%s_Ground' % pre,
                                'source_file': man['ground_texture']})
        mat = man['ground_material']
        if not rv(A + 'exists', {'path': mat}):
            rv(A + 'duplicate', {'path': '/Game/Blockout/Materials/M_Blockout_BeachGround', 'new_path': mat})
        m = {'refPath': mat + '.' + mat.split('/')[-1]}
        for e in rv(MT + 'get_expressions', {'material_or_function': m}):
            if 'TextureSample' in e['refPath']:
                rv(O + 'set_properties', {'instance': e, 'values': json.dumps({'Texture': {'refPath': tex + '.' + tex.split('/')[-1]}})})
        rv(MT + 'recompile', {'material_or_function': m})
        rv(O + 'set_properties', {'instance': act(ac['landscape']), 'values': json.dumps({'LandscapeMaterial': m})})
        out['ground'] = 'ok'

    if 'meshes' in STEPS:
        cdo = {'refPath': '/Script/UnrealEd.Default__FbxStaticMeshImportData'}
        rv(O + 'set_properties', {'instance': cdo, 'values': json.dumps({'VertexColorImportOption': 'Replace'})})
        done = []
        for me in man['meshes']:
            name = me['name']
            if ONLY_MESHES and name.split('_', 2)[2] not in ONLY_MESHES:
                continue
            path = man['asset_folder'] + '/' + name
            for a in actors_labeled(name):
                rv(S + 'remove_from_scene', {'actor': a})
            if rv(A + 'exists', {'path': path}):
                rv(A + 'delete', {'path': path})
            rv(M + 'import_file', {'folder_path': man['asset_folder'], 'asset_name': name, 'source_file': man['src_dir'] + name + '.fbx'})
            mesh = {'refPath': path + '.' + name}
            for slot in rv(M + 'get_material_slots', {'mesh': mesh}):
                rv(M + 'set_material', {'mesh': mesh, 'slot_name': slot, 'material': VC})
            rv(M + 'remove_collisions', {'mesh': mesh})
            bref = json.loads(rv(O + 'get_properties', {'instance': mesh, 'properties': ['BodySetup']}))['BodySetup']
            rv(O + 'set_properties', {'instance': bref, 'values': json.dumps(
                {'CollisionTraceFlag': 'CTF_UseComplexAsSimple' if me['solid'] else 'CTF_UseSimpleAsComplex'})})
            # a mesh with its own Blueprint (the rockfall): the Blueprint is placed and its first component gets the mesh
            a = rv(S + 'add_to_scene_from_asset', {'asset_path': me['blueprint'] or path, 'name': name, 'xform': xf(0, 0, 0)})
            rv(S + 'set_actor_folder', {'actor': a, 'folder_path': me['folder']})
            if me['blueprint']:
                rv(T + 'set_label', {'actor': a, 'label': name})
                c = {'refPath': a['refPath'] + '.' + me['blueprint'].split('/')[-1].replace('BP_', '') + 'Mesh'}
                rv(O + 'set_properties', {'instance': c, 'values': json.dumps({'StaticMesh': mesh})})
                done.append(name.split('_', 2)[2])
                continue
            if not me['shadow']:
                rv(O + 'set_properties', {'instance': comp(a), 'values': json.dumps({'CastShadow': False})})
            if not me['solid'] and not me['walls']:              # soft meshes: no collision on the component either
                bi = body(comp(a)); bi['collisionProfileName'] = 'NoCollision'; bi['collisionEnabled'] = 'NoCollision'
                rv(O + 'set_properties', {'instance': comp(a), 'values': json.dumps({'bUseDefaultCollision': False, 'BodyInstance': bi})})
            done.append(name.split('_', 2)[2])
        out['meshes'] = done

    wall = [m for m in man['meshes'] if m['walls']][0]['name']
    if 'walls' in STEPS:
        for a in actors_labeled(wall):
            c = comp(a)
            bi = body(c)
            bi['collisionProfileName'] = 'Custom'
            bi['collisionEnabled'] = 'QueryAndPhysics'
            bi['collisionResponses'] = {'responseArray': [{'channel': ch, 'response': 'ECR_Ignore'} for ch in WALL_IGNORE]}
            rv(O + 'set_properties', {'instance': c, 'values': json.dumps(
                {'bUseDefaultCollision': False, 'BodyInstance': bi, 'bHiddenInGame': True, 'bVisible': False, 'CastShadow': False})})
            out['walls'] = body(c)['collisionProfileName']

    if 'trees' in STEPS:
        pre = man['tree_label_prefix']
        removed = 0
        for a in rv(S + 'get_actors_in_folder', {'folder_path': 'Blockout/Trees', 'recursive': False}):
            if rv(T + 'get_label', {'actor': a}).startswith(pre):
                rv(S + 'remove_from_scene', {'actor': a}); removed += 1
        for i, t in enumerate(man['trees']):
            a = rv(S + 'add_to_scene_from_asset', {'asset_path': man['tree_asset_prefix'] + t['mesh'], 'name': pre + '%03d' % i,
                                                   'xform': xf(t['x'], t['y'], t['z'], t['yaw'], (t['s'], t['s'], t['s']))})
            rv(S + 'set_actor_folder', {'actor': a, 'folder_path': 'Blockout/Trees'})
        out['trees'] = {'removed': removed, 'placed': len(man['trees'])}

    if 'actors' in STEPS:
        for i, sp in enumerate(man['spawns']):
            rv(T + 'set_actor_transform', {'actor': act(ac['spawn_prefix'] + str(i)),
                                           'xform': xf(sp['p'][0], sp['p'][1], sp['z'] + 0.1, sp['yaw'])})
        ps = man['player_start']
        rv(T + 'set_actor_transform', {'actor': act(ac['player_start']), 'xform': xf(ps['p'][0], ps['p'][1], ps['z'] + 0.95)})
        d = man['director']
        rv(T + 'set_actor_transform', {'actor': act(ac['director']), 'xform': xf(d['p'][0], d['p'][1], d['z'] + 0.5)})
        for p in man['portals']:
            rv(T + 'set_actor_transform', {'actor': act(p['actor']), 'xform': xf(p['p'][0], p['p'][1], p['z'], p['yaw'])})
            rv(T + 'set_label', {'actor': act(p['actor']), 'label': p['label']})
        n = man['nav']
        rv(T + 'set_actor_transform', {'actor': act(ac['nav']), 'xform': {
            'location': {'x': n['location'][0], 'y': n['location'][1], 'z': n['location'][2]},
            'rotation': {'pitch': 0, 'yaw': 0, 'roll': 0},
            'scale': {'x': n['scale'][0], 'y': n['scale'][1], 'z': n['scale'][2]}}})
        out['actors'] = '%d spawns, start, director, %d portals, nav' % (len(man['spawns']), len(man['portals']))

    if 'symbols' in STEPS:
        for s in man['exit_symbols']:
            have = actors_labeled(s['name'])
            # 1.5 m inside the doorway and clear of the top of the gate
            x, y, z = s['p'][0], s['p'][1], s['z']
            d = ex(S + 'trace_world', {'start': xf(x, y, z + 3)['location'], 'end': xf(x, y, z - 7)['location']})
            d = d.get('returnValue') if isinstance(d, dict) else d
            if d is not None:
                z = max(z, z + 3 - d / 100.0 + 1.9)
            f = math.radians(s['yaw'])
            at = xf(x - math.cos(f) * 1.5, y - math.sin(f) * 1.5, z, s['yaw'], (1, 1, 1))
            if s['fixed']:                                      # SYMBOL_POS in the room file
                at = xf(s['fixed'][0], s['fixed'][1], s['fixed'][2], s['yaw'], (1, 1, 1))
            if have:                                            # move the one that is there
                a = have[0]
                rv(T + 'set_actor_transform', {'actor': a, 'xform': at})
            else:
                a = rv(S + 'add_to_scene_from_asset', {
                    'asset_path': '/Game/Systems/RoomFlowSystem/BP_ExitSymbol', 'name': s['name'], 'xform': at})
            rv(O + 'set_properties', {'instance': a, 'values': json.dumps({'PortalIndex': s['index']})})
            rv(S + 'set_actor_folder', {'actor': a, 'folder_path': 'Gameplay/ExitSymbols'})
            rv(T + 'set_label', {'actor': a, 'label': s['name']})
        out['symbols'] = len(man['exit_symbols'])

    if 'sight' in STEPS and man['sightlines']:
        walls_a = actors_labeled(wall)
        saved = []
        for a in walls_a:
            bi = body(comp(a)); saved.append(dict(bi))
            bi['collisionEnabled'] = 'NoCollision'
            rv(O + 'set_properties', {'instance': comp(a), 'values': json.dumps({'BodyInstance': bi})})
        ps = man['player_start']
        sx, sy, sz = ps['p'][0], ps['p'][1], ps['z'] + 1.7
        res = {}
        for k, (x, y, z) in man['sightlines'].items():
            d = ex(S + 'trace_world', {'start': {'x': sx * 100, 'y': sy * 100, 'z': sz * 100},
                                       'end': {'x': x * 100, 'y': y * 100, 'z': z * 100}}).get('returnValue')
            tot = math.sqrt((x - sx) ** 2 + (y - sy) ** 2 + (z - sz) ** 2)
            res[k] = 'clear' if d is None else 'blocked at %.1f of %.1f m' % (d / 100, tot)
        for a, bi in zip(walls_a, saved):
            rv(O + 'set_properties', {'instance': comp(a), 'values': json.dumps({'BodyInstance': bi})})
        out['sight'] = res

    if 'save' in STEPS:
        out['save'] = rv(A + 'save_assets', {'asset_paths': []})
    return out
