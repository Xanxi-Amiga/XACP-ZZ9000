#define main previous_bulk_main
#include "test_a6_bulk.c"
#undef main
#include <math.h>
#include "zzgl_depth_bias.h"
static float tri[3][3]={{-.5f,-.5f,-.1f},{.5f,-.5f,.1f},{.5f,.5f,.3f}};
static const u32 idx[3]={0,1,2};
static const unsigned short ix[3]={0,1,2};
static float fword(u32 u){float f;memcpy(&f,&u,4);return f;}
static void immediate(void){zzglBegin(ZGL_TRIANGLES);for(int i=0;i<3;i++)zzglVertex3fv(tri[i]);zzglEnd();}
static void q3(void){assert(zzgl_draw_q3_elements(3,idx,(const unsigned char*)tri,sizeof tri[0],NULL,0,NULL,0));}
static void offset(float f,float u){zzglPolygonOffset(f,u);zzglEnable(ZGL_POLYGON_OFFSET_FILL);}
static void compare_bias(const u32 *base,const u32 *after,float bias){
    for(unsigned k=0;k<RIX_TRI_DESC_WORDS;k++){
        if(k==24) assert(fabsf(fword(after[k])-fword(base[k])-bias)<2e-7f);
        else if(k==26||k==28) assert(fabsf(fword(after[k])-fword(base[k]))<2e-7f);
        else assert(base[k]==after[k]);
    }
}
int main(void){
    const float unit=1.0f/65535.0f;
    assert(fabsf(zzgl_depth_bias(0,0,.2f,10,0,.3f,0,20,.6f,-1,-2)-(-.02f-2*unit))<1e-7f);
    setup(0);immediate();assert(used==1);memcpy(expected,captured,sizeof captured[0]);
    used=0;zzglPolygonOffset(-1,-2);immediate();assert(!memcmp(expected,captured,sizeof captured[0]));
    const float bias=-.1f/240.0f-2*unit; /* max of x (.1/320), y (.1/240) */
    used=0;offset(-1,-2);immediate();assert(used==1);compare_bias(expected[0],captured[0],bias);
    u32 biased[RIX_TRI_DESC_WORDS];memcpy(biased,captured[0],sizeof biased);
    used=0;zzgl_set_profile(1);immediate();assert(!memcmp(biased,captured[0],sizeof biased));zzgl_set_profile(0);
    used=0;zzglDisable(ZGL_POLYGON_OFFSET_FILL);immediate();assert(!memcmp(expected,captured,sizeof captured[0]));
    used=0;offset(1,2);immediate();compare_bias(expected[0],captured[0],-bias);
    setup(0);zzgl_q3_geometry_fast(1);zzgl_q3_stage_begin();rix_geo_cache_begin();q3();assert(!memcmp(expected,captured,sizeof captured[0]));
    used=0;offset(-1,-2);q3();assert(!memcmp(biased,captured[0],sizeof biased));
    used=0;zzglDisable(ZGL_POLYGON_OFFSET_FILL);q3();assert(!memcmp(expected,captured,sizeof captured[0]));
    rix_geo_cache_end();zzgl_q3_stage_end();
    setup(0);assert(!zzgl_arrays_load(ZGL_VF_POS3,3,&tri[0][0]));offset(-1,-2);zzgl_draw_elements(ZGL_TRIANGLES,3,ix);assert(!memcmp(biased,captured[0],sizeof biased));
    /* Clip one original triangle to a polygon; bias must be uniform over its fan. */
    setup(0);const double plane[4]={1,0,0,0};zzglClipPlane(ZGL_CLIP_PLANE0,plane);zzglEnable(ZGL_CLIP_PLANE0);immediate();unsigned n=used;assert(n==2);memcpy(expected,captured,n*sizeof expected[0]);
    used=0;offset(-1,-2);immediate();assert(used==n);for(unsigned i=0;i<n;i++)compare_bias(expected[i],captured[i],bias);
    assert(!zzglGetError());puts("B1d polygon offset: slope/Z16 units, only depth words changed, sign, enable/disable, immediate, profiled, cached Q3, resident and user-clipped fan OK");
}
