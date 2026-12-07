/* Scalar host differential: record real triangle descriptors emitted by ZZGL.
 * GPU register/frame functions are mocks, not a RasterIX hardware simulation. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "zzgl.h"
#include "rixdesc.h"
#include "rixclip.h"
static u32 captured[4096][RIX_TRI_DESC_WORDS], expected[4096][RIX_TRI_DESC_WORDS];
static unsigned used;
u32 rix_geo_w=640,rix_geo_h_alloc=481;
u32 rix_now(void) { static u32 t;return ++t; }
u32 rix_ticks_to_us(u32 t) { return t; }
u32 rix_fragment(u32 a,int b,u32 c,u32 d,u32 e,u32 f) {return a+b+c+d+e+f;}
int rix_frame_begin(rix_frame *f,const rix_frame_desc *d) {memset(f,0,sizeof *f);f->color=d->color;return 0;}
int rix_frame_tri(rix_frame *f,const u32 *d){assert(used<4096);memcpy(captured[used++],d,sizeof captured[0]);f->tris++;return 0;}
int rix_frame_pump(rix_frame *f){return 0;}
int rix_frame_reg(rix_frame *f,u32 r,u32 v){return 0;}
int rix_frame_features(rix_frame *f,u32 r){return 0;}
int rix_frame_fragment(rix_frame *f,u32 r){return 0;}
int rix_frame_scissor(rix_frame *f,u32 a,u32 b,u32 c,u32 d){return 0;}
int rix_frame_texture(rix_frame *f,const rix_texture *t){return 0;}
int rix_frame_bind_passed(rix_frame *f,u32 seq){return 1;}
u32 rix_frame_last_bind_seq(void){return 0;}
void rix_frame_set_deferred(int on){}
void rix_frame_set_pipelined(int on){}
int rix_frame_pipelined(void){return 0;}
void rix_frame_set_phase(u32 ph){}
int rix_texpool_init(u32 a,u32 b,int c){return 0;}
void rix_tex_free(rix_texture *t){}
void sim_barrier(void){}
void *sim_ptr(u32 a){abort();}
static unsigned rng=12345;
static unsigned rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static float randf(float scale){return ((float)(rnd()>>8)/16777216.0f-0.5f)*scale;}
#define NV 160
#define NI 480
static float xyz[NV][4],uv[NV][2];static unsigned char col[NV][4];static u32 ids[NI];
static void setup(unsigned mode){
 zzgl_config cfg={0};zzgl_target target={0};cfg.width=640;cfg.height=480;cfg.zbuf=0x100000;target.color=0x200000;target.fence=1;
 assert(!zzgl_init(&cfg));zzgl_set_target(&target);zzgl_set_origin_stats(0);
 if(mode&1) zzglEnable(ZGL_CULL_FACE);
 if(mode&2) zzglShadeModel(ZGL_FLAT);
 if(mode&4) {zzglEnable(ZGL_BLEND);zzglBlendFunc(ZGL_SRC_ALPHA,ZGL_ONE);}
 if(mode&8) {float p[16]={1,0,0,0,0,1,0,0,0,0,0,-1,0,0,0,0};zzglMatrixMode(ZGL_PROJECTION);zzglLoadMatrixf(p);}
 used=0;
}
int main(void){
 unsigned total=0;
 for(unsigned mode=0;mode<16;mode++) for(unsigned trial=0;trial<20;trial++) {
  for(unsigned i=0;i<NV;i++) {xyz[i][0]=randf(3.0f);xyz[i][1]=randf(3.0f);xyz[i][2]=randf(2.0f)-0.25f;xyz[i][3]=99;
   uv[i][0]=randf(20.0f);uv[i][1]=randf(20.0f);for(unsigned j=0;j<4;j++)col[i][j]=(unsigned char)rnd();}
  for(unsigned i=0;i<NI;i++)ids[i]=(rnd()>>8)%NV;
  setup(mode);
  for(unsigned off=0;off<NI;) {unsigned n=NI-off<63?NI-off:63;zzglBegin(ZGL_TRIANGLES);
   for(unsigned k=0;k<n;k++){unsigned j=ids[off+k];zzglColor4ubv(col[j]);zzglTexCoord2fv(uv[j]);zzglVertex3fv(xyz[j]);}
   zzglEnd();off+=n;}
  assert(zzglGetError()==0);unsigned n=used;memcpy(expected,captured,n*sizeof expected[0]);
  setup(mode); zzgl_q3_geometry_fast(1);
  assert(zzgl_draw_q3_elements(NI,ids,(const unsigned char*)xyz,sizeof xyz[0],(const unsigned char*)uv,sizeof uv[0],(const unsigned char*)col,sizeof col[0]));
  assert(zzglGetError()==0);assert(n==used);
  if(memcmp(expected,captured,n*sizeof expected[0])) {fprintf(stderr,"descriptor mismatch mode=%u trial=%u n=%u\n",mode,trial,n);return 1;}
  total+=n;
  /* Separate shader scope: positions immutable, UV/color and index subset may change. */
  setup(mode); zzgl_q3_geometry_fast(0);
  assert(zzgl_draw_q3_elements(NI,ids,(const unsigned char*)xyz,sizeof xyz[0],(const unsigned char*)uv,sizeof uv[0],(const unsigned char*)col,sizeof col[0]));
  for(unsigned j=0;j<NV;j++){uv[j][0]+=0.125f;uv[j][1]-=0.25f;col[j][0]^=0x5a;}
  used=0;
  assert(zzgl_draw_q3_elements(NI-3,ids+3,(const unsigned char*)xyz,sizeof xyz[0],(const unsigned char*)uv,sizeof uv[0],(const unsigned char*)col,sizeof col[0]));
  unsigned n2=used;memcpy(expected,captured,n2*sizeof expected[0]);
  setup(mode); zzgl_q3_geometry_fast(1); zzgl_q3_stage_begin();
#ifdef A10_SCOPE_TEST
  rix_geo_cache_begin();
#endif
  for(unsigned j=0;j<NV;j++){uv[j][0]-=0.125f;uv[j][1]+=0.25f;col[j][0]^=0x5a;}
  assert(zzgl_draw_q3_elements(NI,ids,(const unsigned char*)xyz,sizeof xyz[0],(const unsigned char*)uv,sizeof uv[0],(const unsigned char*)col,sizeof col[0]));
  unsigned before=zzgl_get_stats()->verts_xformed;
  for(unsigned j=0;j<NV;j++){uv[j][0]+=0.125f;uv[j][1]-=0.25f;col[j][0]^=0x5a;}
  used=0;
  assert(zzgl_draw_q3_elements(NI-3,ids+3,(const unsigned char*)xyz,sizeof xyz[0],(const unsigned char*)uv,sizeof uv[0],(const unsigned char*)col,sizeof col[0]));
  assert(zzgl_get_stats()->verts_xformed==before);
  assert(n2==used && !memcmp(expected,captured,n2*sizeof expected[0]));
  total+=n2;
  /* Matrix changes invalidate cache even within scope. */
  zzglMatrixMode(ZGL_MODELVIEW); zzglTranslatef(0.1f,0.2f,0.0f); used=0;
  assert(zzgl_draw_q3_elements(NI-3,ids+3,(const unsigned char*)xyz,sizeof xyz[0],(const unsigned char*)uv,sizeof uv[0],(const unsigned char*)col,sizeof col[0]));
  assert(zzgl_get_stats()->verts_xformed>before);
  n2=used; memcpy(expected,captured,n2*sizeof expected[0]);
  zzgl_q3_stage_end();
#ifdef A10_SCOPE_TEST
  rix_geo_cache_end();
#endif
  used=0;
  assert(zzgl_draw_q3_elements(NI-3,ids+3,(const unsigned char*)xyz,sizeof xyz[0],(const unsigned char*)uv,sizeof uv[0],(const unsigned char*)col,sizeof col[0]));
  assert(n2==used && !memcmp(expected,captured,n2*sizeof expected[0]));
  total+=n2;
 }
#ifdef A10_SCOPE_TEST
 assert(rix_geo_cache_hits>0); printf("A10 multipass full ZZGL scope: hits=%u misses=%u\n",rix_geo_cache_hits,rix_geo_cache_misses);
#endif
 printf("A7 bulk+stage: %u exact descriptors (320 sets; stage attributes, matrix invalidation, cull/flat/additive/near clip/repeat)\n",total);
}
