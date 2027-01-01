"""A photo studio for weapon previews, inside Blender: chrome and nebula materials, lights, cameras. Run after a weapon script; not part of the model.
shot(name, direction, target, size, w, h) renders one picture. NEB_COLORS: dark to light."""
import bpy, math
from mathutils import Vector
NEB_COLORS = globals().get('NEB_COLORS', [(.002, .018, .010, 1), (.006, .10, .045, 1), (.03, .42, .16, 1), (.45, 1., .55, 1)])
sc = bpy.context.scene
def setup():
    m = bpy.data.materials['M_Chrome']; m.use_nodes = True; p = m.node_tree.nodes['Principled BSDF']; p.inputs['Base Color'].default_value = (.70, .72, .76, 1); p.inputs['Metallic'].default_value = 1; p.inputs['Roughness'].default_value = .19
    m = bpy.data.materials['M_Nebula']; m.use_nodes = True; nt = m.node_tree; nt.nodes.clear(); N = nt.nodes.new; K = nt.links.new
    p = N('ShaderNodeBsdfPrincipled'); o = N('ShaderNodeOutputMaterial'); K(p.outputs[0], o.inputs[0]); tc = N('ShaderNodeTexCoord'); no = N('ShaderNodeTexNoise'); no.inputs['Scale'].default_value = .13; no.inputs['Detail'].default_value = 9; no.inputs['Distortion'].default_value = 1.8
    cr = N('ShaderNodeValToRGB'); E = cr.color_ramp.elements; E[0].position = .36; E[0].color = NEB_COLORS[0]; E[1].position = .74; E[1].color = NEB_COLORS[3]
    for q, c in ((.48, NEB_COLORS[1]), (.60, NEB_COLORS[2])): e = E.new(q); e.color = c
    vo = N('ShaderNodeTexVoronoi'); vo.inputs['Scale'].default_value = .5; st = N('ShaderNodeValToRGB'); e = st.color_ramp.elements; e[0].color = (1, 1, .85, 1); e[0].position = .03; e[1].position = .08; e[1].color = (0, 0, 0, 1)
    ad = N('ShaderNodeMix'); ad.data_type = 'RGBA'; ad.blend_type = 'ADD'; ad.inputs[0].default_value = 1
    K(tc.outputs['Object'], no.inputs['Vector']); K(tc.outputs['Object'], vo.inputs['Vector']); K(no.outputs[0], cr.inputs[0]); K(vo.outputs['Distance'], st.inputs[0]); K(cr.outputs[0], ad.inputs[6]); K(st.outputs[0], ad.inputs[7]); K(ad.outputs[2], p.inputs['Base Color']); K(ad.outputs[2], p.inputs['Emission Color'])
    p.inputs['Emission Strength'].default_value = .9; p.inputs['Roughness'].default_value = .18; p.inputs['Coat Weight'].default_value = .5
    w = bpy.data.worlds.get('studio') or bpy.data.worlds.new('studio'); sc.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.03, .035, .05, 1); w.node_tree.nodes['Background'].inputs[1].default_value = 1; T = w.node_tree; B = T.nodes['Background']
    if not T.nodes.get('sky'):      # a soft studio sky: flat chrome needs something to reflect
        r_ = T.nodes.new('ShaderNodeValToRGB'); r_.name = 'sky'; g_ = T.nodes.new('ShaderNodeTexCoord'); x_ = T.nodes.new('ShaderNodeSeparateXYZ'); q_ = T.nodes.new('ShaderNodeMath'); q_.operation = 'MULTIPLY_ADD'; q_.inputs[1].default_value = .5; q_.inputs[2].default_value = .5; T.links.new(g_.outputs['Generated'], x_.inputs[0]); T.links.new(x_.outputs[2], q_.inputs[0]); T.links.new(q_.outputs[0], r_.inputs[0])
        E = r_.color_ramp.elements; E[0].color = (.004, .006, .012, 1); E[1].color = (.25, .30, .38, 1)
        for p_, c_ in ((.42, (.015, .02, .035, 1)), (.52, (.10, .12, .17, 1)), (.60, (.55, .6, .68, 1)), (.72, (.09, .11, .16, 1))): e_ = E.new(p_); e_.color = c_
        lp = T.nodes.new('ShaderNodeLightPath'); mx = T.nodes.new('ShaderNodeMix'); mx.data_type = 'RGBA'; mx.inputs[7].default_value = (.012, .016, .026, 1); T.links.new(lp.outputs['Is Camera Ray'], mx.inputs[0]); T.links.new(r_.outputs[0], mx.inputs[6]); T.links.new(mx.outputs[2], B.inputs[0])
    for a in [a for a in bpy.data.objects if a.name.startswith('studio')]: bpy.data.objects.remove(a, do_unlink=True)
    for i, (loc, sx, sy, en, col) in enumerate((((10, -90, 95), 130, 30, 260000, (1, .98, .95)), ((30, -120, -20), 150, 8, 60000, (.85, .95, 1)), ((-70, -60, 20), 20, 80, 70000, (1, 1, 1)), ((110, -40, 30), 20, 70, 60000, (.8, 1, .9)), ((20, 90, 60), 140, 40, 160000, (.8, .95, 1)), ((20, -40, -90), 120, 20, 50000, (.75, .9, 1)))):
        l = bpy.data.lights.new('studio', 'AREA'); l.shape = 'RECTANGLE'; l.size = sx; l.size_y = sy; l.energy = en; l.color = col; a = bpy.data.objects.new('studio%d' % i, l); a.location = loc; a.rotation_euler = (Vector((24, 0, 2)) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler(); sc.collection.objects.link(a)
    c = bpy.data.objects.new('studio_cam', bpy.data.cameras.new('studio')); sc.collection.objects.link(c); sc.camera = c; c.data.type = 'ORTHO'; c.data.clip_end = 2000
    sc.render.engine = 'CYCLES'; sc.cycles.samples = 64; sc.cycles.use_denoising = True; sc.view_settings.view_transform = 'AgX'; sc.view_settings.look = 'AgX - Medium High Contrast'; sc.render.image_settings.file_format = 'PNG'
    sc.cycles.device = 'GPU'
def shot(path, d, to, size, w, h):
    c = sc.camera; c.location = Vector(to) + Vector(d).normalized() * 200; c.rotation_euler = (-Vector(d)).to_track_quat('-Z', 'Y').to_euler(); c.data.ortho_scale = size; sc.render.resolution_x = w; sc.render.resolution_y = h; sc.render.filepath = path; bpy.ops.render.render(write_still=True)
