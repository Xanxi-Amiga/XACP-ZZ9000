# Source provenance

The graphics tree is based on the XACP SDK integration,
whose reference was `sdk/graphics` in Xanxi-Amiga/XACP-ZZ9000 at
`4de6b03a561687d6644841bdf2d4e6ef5ad76a62`. It includes work from the
ZZQuakeGL, ZZQuake2, ZZOpenLara, ZZHalfLife and ZZMiniGL ports.
The bundled sources have since been adapted for ZZQuake3; they are not
bit-identical to the earlier SDK or a new general-purpose SDK release.
RasterIX is by ToNi3141. The reference walker (`librixgpu/rix_walk_model.h`)
retains its original attribution and GPL-3.0-or-later licence; the remaining
ZZGL/librixgpu sources retain their 0BSD notices.

The ZZQuake3 snapshot includes checked PL330 framebuffer copies, including
row-strided transfers for the native 320x240 display mode.
