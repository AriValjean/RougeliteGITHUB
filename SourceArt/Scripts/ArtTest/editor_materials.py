# Art test materials. Sent through the MCP ProgrammaticToolset (paste this whole file as the script, then add a run() that calls the builders in ALL).
# Reads the shader code from Saved/ArtTest/*.txt (copies of SourceArt/Shaders/ArtTest/*.hlsl).
import json
SV = 'C:/Users/ariva/Documents/Unreal Projects/testbackupfolder/RougeLiteProject/Saved/ArtTest/'
A = 'editor_toolset.toolsets.asset.AssetTools.'
O = 'editor_toolset.toolsets.object.ObjectTools.'
MT = 'editor_toolset.toolsets.material.MaterialTools.'
MI = 'editor_toolset.toolsets.material_instance.MaterialInstanceTools.'
E = '/Game/Materials/Environment'
MPC = '/Game/Materials/Looks/MPC_Look'     # NightAmount (0 day, 1 night) and SunDirection, set by ALookDirector (C++)


def ex(t, a):
    r = execute_tool(t, json.dumps(a))
    return r.get('returnValue') if isinstance(r, dict) else r


def ref(p):
    return {'refPath': p + '.' + p.split('/')[-1]}


class B:
    def __init__(s, d, n, props):
        s.path = d + '/' + n; s.m = ref(s.path); s.y = 0
        if not ex(A + 'exists', {'path': s.path}):
            ex(MT + 'create_material', {'folder_path': d, 'asset_name': n})
        for e in ex(MT + 'get_expressions', {'material_or_function': s.m}):
            ex(MT + 'delete_expression', {'material_or_function': s.m, 'expression': e})
        for k, v in props.items():
            ex(O + 'set_properties', {'instance': s.m, 'values': json.dumps({k: v})})

    def n(s, c, props=None, x=-900, y=None):
        if y is None:
            y = s.y; s.y += 110
        e = ex(MT + 'add_expression', {'material_or_function': s.m, 'expression_class': {'refPath': '/Script/' + ('Landscape' if c.startswith('Landscape') else 'Engine') + '.MaterialExpression' + c}, 'x': x, 'y': y})
        if props:
            ex(O + 'set_properties', {'instance': e, 'values': json.dumps(props)})
        return e

    def vec(s, n, c, g='Colors'):
        return (s.n('VectorParameter', {'parameterName': n, 'group': g, 'defaultValue': {'r': c[0], 'g': c[1], 'b': c[2], 'a': 1}}), 'RGBA')

    def sc(s, n, v, g='Look'):
        return (s.n('ScalarParameter', {'parameterName': n, 'group': g, 'defaultValue': v}), '')

    def shared(s, n):
        e = s.n('CollectionParameter'); ex(O + 'set_properties', {'instance': e, 'values': json.dumps({'collection': ref(MPC)})}); ex(O + 'set_properties', {'instance': e, 'values': json.dumps({'parameterName': n})}); return (e, '')

    def blend(s, day, night):
        if not hasattr(s, 'na'): s.na = s.shared('NightAmount')
        l = s.n('LinearInterpolate', None, -600); s.c(*day, l, 'A'); s.c(*night, l, 'B'); s.c(*s.na, l, 'Alpha'); return (l, '')

    def vec2(s, n, day, night):     # one color with a day and a night value
        return s.blend(s.vec(n, day, 'Colors Day'), s.vec(n + '_Night', night, 'Colors Night'))

    def sc2(s, n, day, night, g='Look'):
        return s.blend(s.sc(n, day, g), s.sc(n + '_Night', night, g))

    def masks(s, off):              # UseMeshMasks off = asset-pack meshes, which have no painted masks
        vc, v = s.vc(); w = s.n('StaticSwitchParameter', {'parameterName': 'UseMeshMasks', 'group': 'Look', 'defaultValue': True}, -600)
        s.c(*vc, w, 'True'); s.c(*off, w, 'False'); return (w, '')

    def mask(s, a, ch):
        m = s.n('ComponentMask', {k: k == ch for k in 'rgba'}, -450); s.c(*a, m, ''); return (m, '')

    def c(s, a, o, b, i):
        ex(MT + 'connect_expressions', {'from_expression': a, 'from_output_name': o, 'to_expression': b, 'to_input_name': i})

    def custom(s, f, out, ins, desc, x=-300, y=0):
        code = ex(A + 'read_file', {'file_path': SV + f + '.txt'})
        e = s.n('Custom', {'code': code, 'outputType': out, 'description': desc}, x, y); ks = list(ins)
        for v in ([], [{'inputName': k} for k in ks]):        # clear the default pin first, then set them all
            ex(O + 'set_properties', {'instance': e, 'values': json.dumps({'inputs': v})})
        for k, v in ins.items():
            s.c(v[0], v[1], e, k)
        return e

    def out(s, e, o, p):
        ex(MT + 'connect_to_output', {'expression': e, 'output_name': o, 'material_property': p})

    def vc(s):
        v = s.n('VertexColor'); a = s.n('AppendVector', None, -700, s.y); s.c(v, '', a, 'A'); s.c(v, 'A', a, 'B')
        return (a, ''), v

    def mul(s, a, ao, b, bo, x, y):
        m = s.n('Multiply', None, x, y); s.c(a, ao, m, 'A'); s.c(b, bo, m, 'B'); return m

    def done(s):
        try:
            ex(MT + 'recompile', {'material_or_function': s.m}); return 'ok'
        except Exception as e:
            return str(e)[-1200:]


def env():
    b = B(E, 'M_Env_Stylized', {'bUsedWithNanite': True})
    vc = b.masks((b.n('Constant4Vector', {'constant': {'r': 0, 'g': 1, 'b': 0, 'a': .5}}), '')); wn = (b.n('VertexNormalWS'), ''); wp = (b.n('WorldPosition'), '')
    tx = (b.n('TextureObjectParameter', {'parameterName': 'PaintTexture', 'group': 'Look', 'texture': ref(E + '/T_Stylized_Paint'), 'samplerType': 'SAMPLERTYPE_Masks'}), '')
    cd = b.vec2('ColorDark', (.13, .15, .28), (.02, .03, .13)); cl = b.vec2('ColorLight', (.42, .40, .42), (.10, .13, .34)); ce = b.vec2('ColorEdge', (.82, .74, .60), (.30, .42, .85))
    ci = b.vec2('ColorLine', (.03, .02, .07), (.004, .004, .03)); ct = b.vec2('ColorTop', (.45, .50, .07), (.02, .20, .26))
    ps = b.sc('PaintScale', .28); pt = b.sc('PaintStrength', .55); es = b.sc('EdgeStrength', .75); ls = b.sc('LineStrength', .9); ta = b.sc2('TopAmount', 0, 0); ro = b.sc('Roughness', .9); sp = b.sc('Specular', .25)
    s1 = b.custom('StylizedStone', 'CMOT_Float3', {'VC': vc, 'WN': wn, 'WP': wp, 'Tex': tx, 'ColorDark': cd, 'ColorLight': cl, 'ColorEdge': ce, 'ColorLine': ci, 'ColorTop': ct, 'PaintScale': ps, 'PaintStrength': pt, 'EdgeStrength': es, 'LineStrength': ls, 'TopAmount': ta}, 'Stone, bone, bark')
    s2 = b.custom('StylizedGround', 'CMOT_Float3', {'VC': vc, 'WP': wp, 'Tex': tx, 'ColorDark': cd, 'ColorLight': cl, 'ColorEdge': ce, 'ColorTop': ct, 'PaintScale': ps}, 'Ground', -300, 700)
    sw = b.n('StaticSwitchParameter', {'parameterName': 'IsGround', 'group': 'Look', 'defaultValue': False}, 0, 200)
    b.c(s2, '', sw, 'True'); b.c(s1, '', sw, 'False')
    b.out(sw, '', 'MP_BaseColor'); b.out(ro[0], '', 'MP_Roughness'); b.out(sp[0], '', 'MP_Specular'); b.out(*b.mask(vc, 'g'), 'MP_AmbientOcclusion')
    return b.done()


def foliage():
    b = B(E, 'M_Env_Foliage', {'bUsedWithNanite': True, 'twoSided': True, 'shadingModel': 'MSM_TwoSidedFoliage', 'bTangentSpaceNormal': False})
    lp = (b.n('LocalPosition'), ''); lb = b.n('ObjectLocalBounds')
    vc = b.masks((b.custom('HeightMasks', 'CMOT_Float4', {'LP': lp, 'BMin': (lb, 'Min'), 'BMax': (lb, 'Max')}, 'Masks from height', -900, 1200), '')); wp = (b.n('WorldPosition'), ''); ti = (b.n('Time'), '')
    ra = b.vec2('RootA', (.20, .01, .05), (.05, .01, .16)); ta = b.vec2('TipA', (.95, .13, .07), (.45, .10, .85)); rb = b.vec2('RootB', (.06, .09, .01), (.004, .05, .12)); tb = b.vec2('TipB', (.48, .52, .06), (.03, .42, .55)); up = b.sc('UsePatches', 1)
    ws = b.sc('WindStrength', 7, 'Wind'); tr = b.sc('Translucency', .55); gl = b.sc2('Glow', 0, 0); ro = b.sc('Roughness', .85); sp = b.sc('Specular', .12)
    s1 = b.custom('FoliageColor', 'CMOT_Float3', {'VC': vc, 'RootA': ra, 'TipA': ta, 'RootB': rb, 'TipB': tb, 'UsePatches': up}, 'Plant color')
    w = b.custom('FoliageWind', 'CMOT_Float3', {'VC': vc, 'WP': wp, 'T': ti, 'WindStrength': ws}, 'Wind', -300, 700)
    m1 = b.mul(s1, '', tr[0], '', 0, 150); m3 = b.mul(b.mul(s1, '', *b.mask(vc, 'r'), 0, 300), '', *gl, 150, 300)
    m4 = b.mul(b.n('VertexNormalWS', None, -300, 450), '', b.n('TwoSidedSign', None, -300, 540), '', 0, 450)
    b.out(s1, '', 'MP_BaseColor'); b.out(m1, '', 'MP_SubsurfaceColor'); b.out(m3, '', 'MP_EmissiveColor'); b.out(m4, '', 'MP_Normal'); b.out(ro[0], '', 'MP_Roughness'); b.out(sp[0], '', 'MP_Specular'); b.out(*b.mask(vc, 'g'), 'MP_AmbientOcclusion'); b.out(w, '', 'MP_WorldPositionOffset')
    return b.done()


def landscape():
    b = B(E, 'M_Env_Landscape', {'bUsedWithNanite': True})
    ins = {'WN': (b.n('VertexNormalWS'), ''), 'WP': (b.n('WorldPosition'), '')}
    ins['Tex'] = (b.n('TextureObjectParameter', {'parameterName': 'PaintTexture', 'group': 'Look', 'texture': ref(E + '/T_Stylized_Paint'), 'samplerType': 'SAMPLERTYPE_Masks'}), '')
    for l, w in (('Grass', 1), ('Meadow', 0), ('Path', 0), ('Rock', 0)): ins['W' + l] = (b.n('LandscapeLayerSample', {'parameterName': l, 'previewWeight': w}), '')
    for n, d, k in (('ColorGrass', (.60, .095, .06), (.10, .02, .24)), ('ColorMeadow', (.17, .19, .035), (.01, .09, .15)), ('ColorPathDark', (.52, .33, .17), (.16, .17, .36)), ('ColorPathLight', (.66, .45, .25), (.22, .25, .48)),
                    ('ColorRockDark', (.115, .125, .25), (.02, .03, .13)), ('ColorRockLight', (.40, .38, .42), (.10, .13, .34))): ins[n] = b.vec2(n, d, k)
    ins['PaintScale'] = b.sc('PaintScale', .28); ins['SteepRock'] = b.sc('SteepRock', 1); ins['SteepStart'] = b.sc('SteepStart', .35)
    e = b.custom('StylizedLandscape', 'CMOT_Float3', ins, 'Landscape')
    b.out(e, '', 'MP_BaseColor'); b.out(b.sc('Roughness', .9)[0], '', 'MP_Roughness'); b.out(b.sc('Specular', .1)[0], '', 'MP_Specular')
    return b.done()


def sky():
    b = B(E, 'M_Sky_Cosmic', {'shadingModel': 'MSM_Unlit', 'twoSided': True, 'bIsSky': True})
    D = (b.n('CameraVectorWS'), ''); t = (b.n('Time'), '')
    V = {'Horizon': (1.0, .58, .42), 'Middle': (.10, .42, .92), 'Zenith': (.012, .07, .40), 'NebulaA': (.75, .10, .55), 'NebulaB': (.05, .55, .75), 'PlanetA': (1.0, .33, .16), 'PlanetB': (1.0, .62, .38), 'PlanetC': (.55, .30, .85), 'CloudLit': (1.0, .93, .84), 'CloudShade': (.42, .46, .85)}
    S = {'Nebula': .25, 'Stars': .55, 'PlanetHaze': .16, 'CloudCut': .54, 'CloudAmount': .95}
    ins = {'D': D, 'Time1': t, 'SunDir': b.shared('SunDirection')}
    for k, c in V.items(): ins[k] = b.vec(k, c)
    for k, c in S.items(): ins[k] = b.sc(k, c, 'Sky')
    e = b.custom('CosmicSky', 'CMOT_Float3', ins, 'Cosmic sky'); m = b.mul(e, '', b.sc('Brightness', 1.0, 'Sky')[0], '', 0, 0)
    b.out(m, '', 'MP_EmissiveColor'); return b.done()


def outline():
    b = B('/Game/Materials/PostProcess', 'M_PP_Outline', {'materialDomain': 'MD_PostProcess'})
    r = []
    for loc in ('BL_SceneColorBeforeDOF', 'BL_BeforeTranslucency'):
        try:
            ex(O + 'set_properties', {'instance': b.m, 'values': json.dumps({'blendableLocation': loc})}); r.append(loc); break
        except Exception as e:
            r.append(str(e)[-300:])
    ins = {}
    for k, i in (('S0', 'PPI_PostProcessInput0'), ('S1', 'PPI_SceneDepth'), ('S2', 'PPI_CustomDepth'), ('S3', 'PPI_CustomStencil'), ('S4', 'PPI_WorldNormal')):
        ins[k] = (b.n('SceneTexture', {'sceneTextureId': i}), 'Color')
    ins['Px'] = b.sc('LineWidth', 1.6, 'Lines'); ins['InnerPx'] = b.sc('InnerWidth', 1.0, 'Lines'); ins['InnerStrength'] = b.sc('InnerStrength', .75, 'Lines'); ins['MinFar'] = b.sc('FarWidth', .5, 'Lines'); ins['WorldLines'] = b.sc('WorldLines', 0, 'Lines')
    ins['ColorHero'] = b.vec('ColorHero', (.012, .006, .03)); ins['ColorEnemy'] = b.vec('ColorEnemy', (.012, .006, .03)); ins['ColorLoot'] = b.vec('ColorLoot', (.012, .006, .03))
    e = b.custom('Outline', 'CMOT_Float3', ins, 'Outline'); b.out(e, '', 'MP_EmissiveColor'); return [r, b.done()]


ALL = {'env': env, 'foliage': foliage, 'landscape': landscape, 'sky': sky, 'outline': outline}
