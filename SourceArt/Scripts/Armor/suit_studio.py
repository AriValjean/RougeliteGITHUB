"""Preview studio for the chrome suit: chrome + nebula materials, lights and camera (Cycles on the GPU)."""
import bpy, math
from mathutils import Vector
P = r'C:\Users\ariva\Documents\Unreal Projects\RogueLiteProject'
OUT = P + r'\Saved\ArmorRenders' + '\\'
NEB = [(.010, .002, .05, 1), (.035, .006, .42, 1), (.24, .012, .95, 1), (.72, .22, 1., 1)]
def studio():
    sc = bpy.context.scene
    m = bpy.data.materials['M_Chrome']; m.use_nodes = True; p = m.node_tree.nodes['Principled BSDF']
    p.inputs['Base Color'].default_value = (.70, .72, .76, 1); p.inputs['Metallic'].default_value = 1; p.inputs['Roughness'].default_value = .16
    m = bpy.data.materials['M_Nebula']; m.use_nodes = True; nt = m.node_tree; nt.nodes.clear(); N = nt.nodes.new; K = nt.links.new
    p = N('ShaderNodeBsdfPrincipled'); o = N('ShaderNodeOutputMaterial'); K(p.outputs[0], o.inputs[0]); tc = N('ShaderNodeTexCoord')
    no = N('ShaderNodeTexNoise'); no.inputs['Scale'].default_value = 22; no.inputs['Detail'].default_value = 8; no.inputs['Distortion'].default_value = 1.6
    cr = N('ShaderNodeValToRGB'); E = cr.color_ramp.elements; E[0].position = .36; E[0].color = NEB[1]; E[1].position = .66; E[1].color = NEB[3]; e = E.new(.50); e.color = NEB[2]
    K(tc.outputs['Object'], no.inputs['Vector']); K(no.outputs[0], cr.inputs[0]); K(cr.outputs[0], p.inputs['Base Color']); K(cr.outputs[0], p.inputs['Emission Color'])
    p.inputs['Emission Strength'].default_value = 2.4; p.inputs['Roughness'].default_value = .2
    w = bpy.data.worlds.get('suit_studio') or bpy.data.worlds.new('suit_studio'); sc.world = w; w.use_nodes = True; T = w.node_tree; T.nodes.clear()
    ou = T.nodes.new('ShaderNodeOutputWorld'); B = T.nodes.new('ShaderNodeBackground'); T.links.new(B.outputs[0], ou.inputs[0])
    g = T.nodes.new('ShaderNodeTexCoord'); x = T.nodes.new('ShaderNodeSeparateXYZ'); q = T.nodes.new('ShaderNodeMath'); q.operation = 'MULTIPLY_ADD'; q.inputs[1].default_value = .5; q.inputs[2].default_value = .5
    r = T.nodes.new('ShaderNodeValToRGB'); T.links.new(g.outputs['Generated'], x.inputs[0]); T.links.new(x.outputs[2], q.inputs[0]); T.links.new(q.outputs[0], r.inputs[0])
    E = r.color_ramp.elements; E[0].color = (.004, .005, .012, 1); E[1].color = (.10, .12, .18, 1)
    for a, c in ((.40, (.012, .014, .03, 1)), (.50, (.05, .06, .10, 1)), (.58, (.20, .22, .30, 1)), (.70, (.04, .05, .08, 1))): e = E.new(a); e.color = c
    lp = T.nodes.new('ShaderNodeLightPath'); mx = T.nodes.new('ShaderNodeMix'); mx.data_type = 'RGBA'; mx.inputs[7].default_value = (.006, .007, .014, 1)
    T.links.new(lp.outputs['Is Camera Ray'], mx.inputs[0]); T.links.new(r.outputs[0], mx.inputs[6]); T.links.new(mx.outputs[2], B.inputs[0])
    for a in [a for a in bpy.data.objects if a.name.startswith('studio') or a.name == 'Light']: bpy.data.objects.remove(a, do_unlink=True)
    for i, (loc, sx, sy, en, col) in enumerate((((-2.2, -2.6, 2.3), .5, 2.8, 150, (1, .98, .96)), ((2.8, -1.6, 1.2), .35, 2.6, 75, (.85, .9, 1)), ((-2.4, 2.2, 1.6), .6, 2.6, 150, (.75, .82, 1)),
                                                ((2.4, 2.4, 1.9), .6, 2.6, 150, (.85, .8, 1)), ((0, 0, 4.2), 1.6, 1.6, 70, (1, 1, 1)), ((0, 4, 1.0), .25, 2.4, 40, (1, 1, 1)))):
        l = bpy.data.lights.new('studio', 'AREA'); l.shape = 'RECTANGLE'; l.size = sx; l.size_y = sy; l.energy = en * .42; l.color = col
        a = bpy.data.objects.new('studio%d' % i, l); a.location = loc; a.rotation_euler = (Vector((0, 0, 1)) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler(); sc.collection.objects.link(a)
    sc.render.engine = 'CYCLES'; sc.cycles.device = 'GPU'; sc.cycles.samples = 96; sc.cycles.use_denoising = True
    sc.view_settings.view_transform = 'Khronos PBR Neutral'; sc.view_settings.look = 'None'; sc.render.image_settings.file_format = 'PNG'
def bloom():
    sc = bpy.context.scene; g = None; old = bpy.data.node_groups.get('SuitBloom')
    if old: bpy.data.node_groups.remove(old)
    if not g:
        g = bpy.data.node_groups.new('SuitBloom', 'CompositorNodeTree'); g.interface.new_socket('Image', in_out='OUTPUT', socket_type='NodeSocketColor')
        r = g.nodes.new('CompositorNodeRLayers'); gl = g.nodes.new('CompositorNodeGlare'); o = g.nodes.new('NodeGroupOutput'); g.links.new(r.outputs['Image'], gl.inputs['Image']); g.links.new(gl.outputs['Image'], o.inputs[0])
        gl.inputs['Type'].default_value = 'Bloom'; gl.inputs['Threshold'].default_value = 1.1; gl.inputs['Strength'].default_value = .16; gl.inputs['Size'].default_value = .45
    sc.compositing_node_group = g; sc.render.use_compositing = True
def shot(name, deg, z=.9, size=1.95, w=700, h=1300, x=0, elev=0, y=0):
    sc = bpy.context.scene; c = bpy.data.objects['Camera']; sc.camera = c; c.data.type = 'ORTHO'; c.data.ortho_scale = size
    a = math.radians(deg); el = math.radians(elev); d = Vector((math.sin(a) * math.cos(el), -math.cos(a) * math.cos(el), math.sin(el)))
    c.location = Vector((x, y, z)) + d * 5; c.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
    sc.render.resolution_x = w; sc.render.resolution_y = h; sc.render.filepath = OUT + name + '.png'; bpy.ops.render.render(write_still=True)
def pose(rots):
    """rots: bone -> (x, y, z) degrees about world axes, parents first."""
    from mathutils import Matrix, Euler
    a = bpy.data.objects['root']; W = a.matrix_world
    for b in a.pose.bones: b.matrix_basis.identity()
    bpy.context.view_layer.update()
    for n, r in rots:
        b = a.pose.bones[n]; M = W @ b.matrix; h = M.translation.copy(); R = Euler([math.radians(q) for q in r]).to_matrix().to_4x4()
        b.matrix = W.inverted() @ (Matrix.Translation(h) @ R @ Matrix.Translation(-h) @ M); bpy.context.view_layer.update()
COMBAT = [('spine_03', (8, 0, -14)), ('head', (-6, 0, 14)), ('thigh_l', (-62, 0, 4)), ('calf_l', (78, 0, 0)), ('foot_l', (-16, 0, 0)), ('thigh_r', (22, 0, -4)), ('calf_r', (26, 0, 0)), ('foot_r', (-40, 0, 0)),
          ('upperarm_l', (-38, 18, 10)), ('lowerarm_l', (-60, 0, -20)), ('upperarm_r', (26, -26, 0)), ('lowerarm_r', (-50, 0, 20))]
