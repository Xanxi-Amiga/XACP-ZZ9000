/* Exercise the actual ZZGL plane state and homogeneous polygon clipper. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "../vendor/graphics/zzgl/zzgl.c"
static int closef(float a,float b){return fabsf(a-b)<0.0001f;}
static rix_clipvert cv(float x,float y,float z,float w,float u) {
    rix_clipvert v={x,y,z,w,u,u, u,u,u,u};return v;
}
int main(void){
    const double plane[4]={1,0,0,0};
    float mv[16]={2,0,0,0, 0,3,0,0, 0,0,4,0, 5,0,0,1};
    float pr[16]={2,0,0,0, 0,2,0,0, 0,0,-1.2f,-1, 0,0,-2.2f,0};
    rix_clipvert a[3]={cv(-2,0,0,1,0),cv(2,0,0,1,1),cv(2,2,0,1,1)}, out[RIX_CLIP_MAX];
    float p[4]={1,0,0,0};
    zzglLoadMatrixf(mv); zzglClipPlane(ZGL_CLIP_PLANE0,plane);
    assert(closef(G.user_clip_eye[0],.5f)&&closef(G.user_clip_eye[3],-2.5f));
    zzglMatrixMode(ZGL_PROJECTION);zzglLoadMatrixf(pr);
    zzglMatrixMode(ZGL_MODELVIEW);zzglLoadIdentity();
    zzglEnable(ZGL_CLIP_PLANE0);update_mvp();assert(G.user_clip_valid);
    rix_clipvert boundary=cv(10,0,1.4f,3,0), inside=cv(12,0,1.4f,3,0), outside=cv(8,0,1.4f,3,0);
    assert(closef(user_clip_distance(&boundary),0));assert(user_clip_distance(&inside)>0);assert(user_clip_distance(&outside)<0);
    zzglDisable(ZGL_CLIP_PLANE0);assert(!G.user_clip_on);
    zzglEnable(ZGL_CLIP_PLANE0);update_mvp();assert(G.user_clip_valid);
    /* Clip one outside corner, with UV and RGBA interpolation. */
    unsigned n=rix_clip_plane(a,3,p,out);assert(n==4);
    for(unsigned i=0;i<n;i++){assert(out[i].x>=-0.0001f);if(closef(out[i].x,0)){assert(closef(out[i].u,.5f)&&closef(out[i].a,.5f));}}
    /* All outside / all inside / exact boundary (no duplicate). */
    a[1].x=-1;a[2].x=-1;assert(rix_clip_plane(a,3,p,out)==0);
    a[0].x=0;a[1].x=1;a[2].x=1;assert(rix_clip_plane(a,3,p,out)==3);
    a[2].x=-1;assert(rix_clip_plane(a,3,p,out)==3);
    /* General homogeneous plane, including w and depth; compose with near clip. */
    float oblique[4]={1,0,1,-1};
    a[0]=cv(-3,0,0,1,0);a[1]=cv(4,0,1,2,1);a[2]=cv(3,3,2,3,1);
    n=rix_clip_plane(a,3,oblique,out);assert(n==4);
    rix_clipvert near[RIX_CLIP_MAX];n=rix_clip_near(out,n,1.8f,near);assert(n>=3&&n<=5);
    for(unsigned i=0;i<n;i++){assert(near[i].w>=1.8f);assert(near[i].x+near[i].z-near[i].w>=-.0001f);}
    puts("B1c: plane inverse-transpose, fixed eye plane, enable/disable, homogeneous clipping, interpolation, near composition OK");
}
