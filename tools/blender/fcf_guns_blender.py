# guns from the CC0 pack -> one header: per gun, vertex-coloured (base colour baked in), in the game's gun frame
# (x side, y up, z down the barrel), placed so its grip sits where the hand holds (gunGrip), and its fore-end point
import bpy, sys, json, os, math
from mathutils import Vector
args = json.loads(sys.argv[sys.argv.index('--') + 1]); res = {}
GRIP = Vector((0, -0.025, -0.005))   # (foot.h gunGrip: where the hand holds, in the gun's frame)
for g in args:
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=g['fbx'])
    ims = bpy.data.images.load(g['tex']); w, h = ims.size; px = list(ims.pixels[:])
    def col(uv):
        x = int((uv[0] % 1.0) * (w - 1)); y = int((uv[1] % 1.0) * (h - 1)); i = (y * w + x) * 4; return (px[i], px[i + 1], px[i + 2])
    objs = [o for o in bpy.data.objects if o.type == 'MESH']
    if g.get('dec', 1) < 1:
        for o in objs: m = o.modifiers.new('d', 'DECIMATE'); m.ratio = g['dec']
    dg = bpy.context.evaluated_depsgraph_get(); dg.update()
    grip = Vector(g['grip']); tris = []
    sc = g.get('scale', 1.0)
    def to_game(p): q = (Vector((p.x, p.z, p.y)) - Vector((grip.x, grip.z, grip.y))) * sc; return q + GRIP   # (blender x, y fwd, z up -> game x, y up, z fwd; the grip onto the hand)
    for o in objs:
        if any(s in o.name for s in g.get('skip', [])): continue
        oe = o.evaluated_get(dg); me = oe.to_mesh(); me.calc_loop_triangles(); uvl = me.uv_layers.active.data if me.uv_layers.active else None
        mw = o.matrix_world; nw = mw.to_3x3().inverted().transposed()
        for lt in me.loop_triangles:
            cs = []
            for k in range(3):
                li = lt.loops[k]; v = me.vertices[me.loops[li].vertex_index]; p = to_game(mw @ v.co); n = nw @ me.loops[li].normal; n = Vector((n.x, n.z, n.y)).normalized()
                cs.append(([round(p.x, 5), round(p.y, 5), round(p.z, 5)], [round(n.x, 3), round(n.y, 3), round(n.z, 3)], [round(c, 3) for c in (col(uvl[li].uv) if uvl else (0.2, 0.2, 0.2))]))
            # (the swap of y and z mirrors the mesh: turn each triangle back round)
            tris.append([cs[0], cs[2], cs[1]])
        oe.to_mesh_clear()
    fore = to_game(Vector(g['fore'])); muzzle = max(c[0][2] for t in tris for c in t)
    res[g['name']] = { 'tris': tris, 'fore': [round(fore.x, 4), round(fore.y, 4), round(fore.z, 4)], 'muzzle': round(muzzle, 4) }
    print(g['name'], 'tris', len(tris), 'fore', res[g['name']]['fore'], 'muzzle z', round(muzzle, 3))
json.dump(res, open('/tmp/fcf_guns.json', 'w'))
