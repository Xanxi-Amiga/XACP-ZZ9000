/* Use the existing B1a mock GPU to record real emitted descriptors. */
#define main previous_bulk_main
#include "test_a6_bulk.c"
#undef main
static float tri[3][3]={{-.5f,-.5f,0},{.5f,-.5f,0},{.5f,.5f,0}};
static float fan[6][3]={{0,-.5f,0},{.5f,-.5f,0},{.5f,.5f,0},{0,-.5f,0},{.5f,.5f,0},{0,0,0}};
static const double plane[4]={1,0,0,0};
static void immediate(float v[][3],u32 n){zzglBegin(ZGL_TRIANGLES);for(u32 i=0;i<n;i++)zzglVertex3fv(v[i]);zzglEnd();}
static void plane_on(void){zzglClipPlane(ZGL_CLIP_PLANE0,plane);zzglEnable(ZGL_CLIP_PLANE0);}
int main(void){
    const u32 idx[3]={0,1,2}; const unsigned short ix[3]={0,1,2};
    setup(0); immediate(fan,6); unsigned n=used; assert(n==2);memcpy(expected,captured,n*sizeof expected[0]);
    setup(0);plane_on();immediate(tri,3);assert(used==n&&!memcmp(expected,captured,n*sizeof expected[0]));
    setup(0);plane_on();zzgl_q3_geometry_fast(1);zzgl_q3_stage_begin();
    assert(zzgl_draw_q3_elements(3,idx,(const unsigned char*)tri,sizeof tri[0],NULL,0,NULL,0));
    assert(used==n&&!memcmp(expected,captured,n*sizeof expected[0]));
    used=0;zzglDisable(ZGL_CLIP_PLANE0);assert(zzgl_draw_q3_elements(3,idx,(const unsigned char*)tri,sizeof tri[0],NULL,0,NULL,0));assert(used==1);
    used=0;zzglEnable(ZGL_CLIP_PLANE0);assert(zzgl_draw_q3_elements(3,idx,(const unsigned char*)tri,sizeof tri[0],NULL,0,NULL,0));assert(used==n&&!memcmp(expected,captured,n*sizeof expected[0]));
    zzgl_q3_stage_end();
    setup(0);plane_on();assert(zzgl_arrays_load(ZGL_VF_POS3,3,&tri[0][0])==0);zzgl_draw_elements(ZGL_TRIANGLES,3,ix);assert(used==n&&!memcmp(expected,captured,n*sizeof expected[0]));
    used=0;zzglTranslatef(-1,0,0);immediate(tri,3);assert(used==0);
    assert(!zzglGetError());puts("B1c real descriptor emission: immediate, Q3 indexed cached, resident indexed, enable/disable, all-outside OK");
}
