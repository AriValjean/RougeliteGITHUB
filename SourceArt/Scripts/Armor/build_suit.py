"""Rebuilds the chrome suit from start to finish. In Blender, with SourceArt/Armor/SKM_ChromeSuit.blend open: Scripting tab, open this file, Run Script (about a minute).
Steps: clean base from Quinn -> cut and raise the armor -> game mesh -> skin -> save FBX. The design itself (every line and plate) is design() in chrome_suit.py."""
import bpy, sys, os, importlib
P = r'C:\Users\ariva\Documents\Unreal Projects\RogueLiteProject'; D = P + r'\SourceArt\Scripts\Armor'
if D not in sys.path: sys.path.insert(0, D)
sys.dont_write_bytecode = True
import suit_base as sb, suit_studio as st, chrome_suit as cs, suit_export as se
for m in (sb, st, cs, se): importlib.reload(m)
if 'SuitBase' not in bpy.data.objects:      # the clean body, kept so a redesign doesn't have to remake it
    V, F, _ = sb.build_base(); b = sb.to_mesh('SuitBase', V, F); b.hide_render = True; b.hide_set(True)
V, F = sb.arrays(bpy.data.objects['SuitBase'].data)
X, F2, neb, uv, body = cs.build(V, F)
cs.finish(*cs.join([(X, F2, neb, uv), cs.collar(body)] + cs.star(X, F2)))
g = se.game_mesh(); se.skin(g); se.chrome_uv(g)
h = bpy.data.objects['SuitHigh']; h.hide_render = True; h.hide_set(True)
st.studio(); st.bloom(); st.pose([]); se.fbx(g, P + r'\SourceArt\Armor\SKM_ChromeSuit.fbx')
for n in ('SuitHigh', 'SuitBase'): bpy.data.objects[n].hide_set(True)
