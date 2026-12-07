from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[1]
g='vendor/graphics/librixgpu/'
with tempfile.TemporaryDirectory() as d:
    exe=Path(d)/'clip'
    subprocess.run(['cc','-std=gnu11','-O2','-ffunction-sections','-fdata-sections','-DRIX_HOST_SIM','-DZZQ2RIX_HOST','-I'+g,'tests/test_b1c_clip.c',g+'rixclip.c','-Wl,--gc-sections','-lm','-o',str(exe)],cwd=r,check=True)
    subprocess.run([str(exe)],check=True)
    gfx='vendor/graphics/'
    draw=Path(d)/'draw'
    subprocess.run(['cc','-O2','-DRIX_HOST_SIM','-ffunction-sections','-fdata-sections','-I'+gfx+'zzgl','-I'+g,'tests/test_b1c_draw.c',gfx+'zzgl/zzgl.c',g+'rixclip.c',g+'rixdesc.c','-Wl,--gc-sections','-lm','-o',str(draw)],cwd=r,check=True)
    subprocess.run([str(draw)],check=True)
z=(r/'vendor/graphics/zzgl/zzgl.c').read_text();gl=(r/'core/glimp.c').read_text();q=(r/'vendor/ioq3/code/renderergl1/tr_backend.c').read_text()
assert 'if (mode == ZGL_TRIANGLES && !G.user_clip_on && !G.en_cull' in z
assert 'n=rix_clip_plane(in,3u,G.user_clip_h,uc)' in z
assert 'qglClipPlane = wrap_ClipPlane' in gl and 'zzglClipPlane(plane,equation)' in gl
assert 'qglClipPlane (GL_CLIP_PLANE0, plane2);' in q and 'qglEnable (GL_CLIP_PLANE0);' in q
