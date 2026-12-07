"""1.0: no ZZGL snap of additive vertices in the dynamic light pass of the
renderer (Quake III draws it with depth EQUAL; the snap moved x,y and not z and
drew diagonal lines; turning it off around that pass removed them on the
A4000). The snap is restored right after; vendor/graphics is not modified."""
import os
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
s = open(os.path.join(root, "vendor/ioq3/code/renderergl1/tr_shade.c"), encoding="latin-1").read()
blk = s[s.index("ProjectDlightTexture_scalar"):s.index("static void ProjectDlightTexture( void )")]
d = blk.index("R_DrawElements( numIndexes, hitIndexes );")
assert blk.count("R_DrawElements( numIndexes, hitIndexes );") == 1
assert blk.index("zzgl_additive_snap = 0;") < d < blk.index("zzgl_additive_snap = old_snap;")
z = open(os.path.join(root, "vendor/graphics/zzgl/zzgl.c"), encoding="latin-1").read()
assert "static int additive_now(void) { return zzgl_additive_snap && G.en_blend && G.blend_d == ZGL_ONE; }" in z
print("dynamic light pass without the additive snap: OK")
