# EyeBall Nate -> vertex-coloured triangles (texture colours baked in), tentacles slimmed, each vertex tagged with its part
import bpy, bmesh, sys, json, math
from mathutils import Vector
bpy.ops.wm.open_mainfile(filepath=sys.argv[-2]); out = sys.argv[-1]
imgcache = {}
def tex_of(mat):
    if not mat or not mat.node_tree: return None
    for n in mat.node_tree.nodes:
        if n.type == 'TEX_IMAGE' and n.image:
            im = n.image
            if im.size[0] == 0:   # (the paths saved in the .blend are the maker's: load from the Textures folder beside it)
                import os
                d = os.path.join(os.path.dirname(sys.argv[-2]), 'Textures'); base = os.path.basename(im.filepath.replace('\\', '/')) or im.name
                for cand in (base, im.name, im.name + '.png'):
                    fp = os.path.join(d, cand)
                    if os.path.exists(fp): im.filepath = fp; im.reload(); break
            if im.name not in imgcache:
                w, h = im.size; px = list(im.pixels[:]) if w * h else []; imgcache[im.name] = (w, h, px)
            return imgcache[im.name]
    return None
def base_of(mat):
    if mat and mat.node_tree:
        for n in mat.node_tree.nodes:
            if n.type == 'BSDF_PRINCIPLED': c = n.inputs['Base Color'].default_value; return (c[0], c[1], c[2])
    return (0.7, 0.6, 0.55)
def sample(t, uv):
    w, h, px = t
    if not w: return (0.7, 0.6, 0.6)
    x = int((uv[0] % 1.0) * (w - 1)); y = int((uv[1] % 1.0) * (h - 1)); i = (y * w + x) * 4
    return (px[i], px[i + 1], px[i + 2])
tris = []   # (part, [ (pos, normal, colour) x3 ])
for o in bpy.data.objects:
    if o.type != 'MESH': continue
    if o.name.startswith('Tentacle') and not o.name.startswith('TentacleSpike'):
        m = o.modifiers.new('dec', 'DECIMATE'); m.ratio = float(sys.argv[-3])
    else:
        for m in o.modifiers:
            if m.type == 'SUBSURF': m.levels = 1 if o.name.startswith('Sclera') else int(sys.argv[-4])
dg = bpy.context.evaluated_depsgraph_get(); dg.update()
for o in bpy.data.objects:
    if o.type != 'MESH': continue
    part = 2 if o.name.startswith('Tentacle') and not o.name.startswith('TentacleSpike') else (1 if o.name.startswith('Sclera') else 0)
    oe = o.evaluated_get(dg); me = oe.to_mesh(); me.calc_loop_triangles()
    uvl = me.uv_layers.active.data if me.uv_layers.active else None
    mw = o.matrix_world; nw = mw.to_3x3().inverted().transposed()
    tid = -1
    if part == 2: tid = int(o.name.split('.')[1]) if '.' in o.name else 0
    for lt in me.loop_triangles:
        mat = me.materials[lt.material_index] if lt.material_index < len(me.materials) else None
        t = tex_of(mat); bc = base_of(mat); corners = []
        for k in range(3):
            li = lt.loops[k]; vi = me.loops[li].vertex_index
            p = mw @ me.vertices[vi].co; n = (nw @ (me.loops[li].normal if hasattr(me.loops[li], 'normal') else lt.normal)).normalized()
            col = sample(t, uvl[li].uv) if (t and uvl) else bc
            corners.append(([round(p.x, 4), round(p.y, 4), round(p.z, 4)], [round(n.x, 3), round(n.y, 3), round(n.z, 3)], [round(c, 3) for c in col]))
        tris.append((part, tid, corners, mat.name if mat else ''))
    oe.to_mesh_clear()
json.dump(tris, open(out, 'w'))
print('tris', len(tris), 'by part', {p: sum(1 for t in tris if t[0] == p) for p in (0, 1, 2)})
