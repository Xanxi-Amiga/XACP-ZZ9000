/* Exact descriptor comparisons for scoped geometry reuse; no GPU simulation. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "rixdesc.h"
u32 rix_geo_w=640,rix_geo_h_alloc=481;
static u32 rng=0x5ca7a10;
static u32 rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static float f(float range){return (float)(rnd()>>8)*(range/16777216.0f);}
static void attrib(rix_vertex *v){v->z=f(1);v->invw=0.01f+f(1);v->u=f(12)-6;v->v=f(12)-6;v->r=f(1);v->g=f(1);v->b=f(1);v->a=f(1);}
int main(void){
 u32 ref[39],got[39],total=0;
 for(int norm=0;norm<2;norm++) {
  rix_tex_wnorm=norm;
  for(int i=0;i<20000;i++) {
   rix_vertex v[3];
   for(int j=0;j<3;j++){v[j].sx=f(638);v[j].sy=f(478);attrib(&v[j]);}
   rix_geo_cache_begin();
   if(!rix_tri_desc(v,v+1,v+2,got)){rix_geo_cache_end();continue;}
   for(int j=0;j<3;j++)attrib(&v[j]);
   u32 h=rix_geo_cache_hits;
   assert(rix_tri_desc(v,v+1,v+2,got));assert(rix_geo_cache_hits==h+1);
   rix_geo_cache_end();assert(rix_tri_desc(v,v+1,v+2,ref));assert(!memcmp(ref,got,sizeof ref));total++;
   /* Epoch change forces a miss, even with identical positions. */
   rix_geo_cache_begin();h=rix_geo_cache_hits;u32 m=rix_geo_cache_misses;
   assert(rix_tri_desc(v,v+1,v+2,got));assert(rix_geo_cache_hits==h && rix_geo_cache_misses==m+1);assert(!memcmp(ref,got,sizeof ref));
   /* Geometry/state change cannot reuse a stale record. */
   rix_geo_w=320;h=rix_geo_cache_hits;m=rix_geo_cache_misses;
   int ok=rix_tri_desc(v,v+1,v+2,got);assert(h==rix_geo_cache_hits && m==rix_geo_cache_misses);rix_geo_cache_end();assert(ok==rix_tri_desc(v,v+1,v+2,ref));if(ok)assert(!memcmp(ref,got,sizeof ref));rix_geo_w=640;
  }
 }
 /* Deliberate table collisions and repeated passes across a large batch. */
 enum {N=4096};static rix_vertex vv[N][3];static u32 rr[N][39];static int valid[N];
 rix_geo_cache_begin();for(int i=0;i<N;i++){for(int j=0;j<3;j++){vv[i][j].sx=f(638);vv[i][j].sy=f(478);attrib(&vv[i][j]);}valid[i]=rix_tri_desc(vv[i],vv[i]+1,vv[i]+2,rr[i]);}
 for(int i=0;i<N;i++){assert(valid[i]==rix_tri_desc(vv[i],vv[i]+1,vv[i]+2,got));if(valid[i])assert(!memcmp(rr[i],got,sizeof got));}
 rix_geo_cache_end();
 /* Bypass alternate descriptor math and diagnostics. */
 for(int i=0;i<3;i++){rix_vertex *v=vv[0];rix_geo_cache_begin();rix_box_fit=i==0;rix_fill_rule=i==1;rix_desc_delta=i==2;u32 h=rix_geo_cache_hits,m=rix_geo_cache_misses;int ok=rix_tri_desc(v,v+1,v+2,got);assert(rix_geo_cache_hits==h&&rix_geo_cache_misses==m);rix_geo_cache_end();assert(ok==rix_tri_desc(v,v+1,v+2,ref));if(ok)assert(!memcmp(ref,got,sizeof ref));rix_box_fit=rix_fill_rule=rix_desc_delta=0;}
 printf("A10 geometry cache: %u changed-attribute exact descriptor cases, 4096 collision checks; hits=%u misses=%u\n",total,rix_geo_cache_hits,rix_geo_cache_misses);
}
