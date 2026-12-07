/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "renderergl1/tr_local.h"
#include "zzgl.h"
#include "rixdesc.h"
#include "port.h"
#include "wire.h"
extern int zzgl_additive_snap;
unsigned q3_deform_us;

void (APIENTRYP qglActiveTextureARB)(GLenum);
void (APIENTRYP qglClientActiveTextureARB)(GLenum);
void (APIENTRYP qglMultiTexCoord2fARB)(GLenum,GLfloat,GLfloat);
void (APIENTRYP qglLockArraysEXT)(GLint,GLsizei);
void (APIENTRYP qglUnlockArraysEXT)(void);
GetStringiproc *qglGetStringi;
int qglMajorVersion=1,qglMinorVersion=1;

struct array { const unsigned char *base; size_t step; int on; };
static struct array vertex, uv, color;
static void set_pointer(struct array *a,int stride,int size,const void *ptr) {
    a->base=ptr; a->step=stride?stride:size;
}
static void vertex_pointer(GLint n,GLenum type,GLsizei stride,const void *p) {
    if(type!=GL_FLOAT || n<3 || n>4) Sys_Error("VertexPointer format");
    set_pointer(&vertex,stride,n*sizeof(float),p);
}
static void uv_pointer(GLint n,GLenum type,GLsizei stride,const void *p) {
    if(type!=GL_FLOAT || n!=2) Sys_Error("TexCoordPointer format");
    set_pointer(&uv,stride,2*sizeof(float),p);
}
static void color_pointer(GLint n,GLenum type,GLsizei stride,const void *p) {
    if(type!=GL_UNSIGNED_BYTE || n!=4) Sys_Error("ColorPointer format");
    set_pointer(&color,stride,4,p);
}
static void array_state(GLenum cap,int on) {
    if(cap==GL_COLOR_ARRAY) color.on=on;
    else if(cap==GL_TEXTURE_COORD_ARRAY) uv.on=on;
    else if(cap==GL_VERTEX_ARRAY) vertex.on=on;
    else Sys_Error("Client array %x",cap);
}
static void enable_array(GLenum cap) { array_state(cap,1); }
static void disable_array(GLenum cap) { array_state(cap,0); }
static void element(GLint i) {
    if(color.on) zzglColor4ubv(color.base+i*color.step);
    if(uv.on) zzglTexCoord2fv((const float *)(uv.base+i*uv.step));
    zzglVertex3fv((const float *)(vertex.base+i*vertex.step));
}
void port_stage_begin(void) {
    if(!(port_option(OPTIONS)&OPT_NOSTAGECACHE)) {
        zzgl_q3_stage_begin();
        if(port_option(OPTIONS)&OPT_DESCCACHE) rix_geo_cache_begin();
    }
}
void port_stage_end(void) { zzgl_q3_stage_end(); rix_geo_cache_end(); }
static void draw(GLenum mode,GLsizei count,GLenum type,const void *indices) {
    if(mode!=GL_TRIANGLES || type!=GL_UNSIGNED_INT || count%3)
        Sys_Error("DrawElements mode=%x type=%x count=%d",mode,type,count);
    const GLuint *index=indices;
    if((port_option(OPTIONS)&OPT_BULK) && vertex.on && count>0 &&
       zzgl_draw_q3_elements((u32)count,(const u32*)index,vertex.base,vertex.step,
                             uv.on?uv.base:NULL,uv.step,color.on?color.base:NULL,color.step)) return;
    port_stage_end();
    if((port_option(OPTIONS)&OPT_INDEXED) && vertex.on) {
        /* Preserve triangle order and provoking vertex; reuse transformed vertices
           only within each original <=63-index batch. */
        while(count>0) {
            unsigned ids[63]; unsigned char idx[63]; unsigned n=0;
            int batch=count<63?count:63;
            zzglBegin(mode);
            for(int i=0;i<batch;i++) {
                unsigned v=*index++, j=0;
                while(j<n && ids[j]!=v) j++;
                if(j==n) { ids[n++]=v; element(v); }
                idx[i]=(unsigned char)j;
            }
            zzglEndIndexed(idx,batch);
            count-=batch;
        }
        return;
    }
    /* Keep triangle boundaries inside the 64-vertex ZZGL immediate buffer. */
    while(count>0) {
        int batch=count<63?count:63;
        zzglBegin(mode);
        for(int i=0;i<batch;i++) element(*index++);
        zzglEnd();
        count-=batch;
    }
}
static void depth_mask(GLboolean flag) { zzglDepthMask(flag); }
static void color_mask(GLboolean r,GLboolean g,GLboolean b,GLboolean a) { zzglColorMask(r,g,b,a); }
static void tex_param(GLenum t,GLenum p,GLint v) { zzglTexParameterf(t,p,v); }
static void get_int(GLenum p,GLint *v) { if(p==GL_PACK_ALIGNMENT) *v=4; else { s32 value=0; zzglGetIntegerv(p,&value); *v=value; } }
static void disable_cap(GLenum cap) { zzglDisable(cap); }
static void enable_cap(GLenum cap) { zzglEnable(cap); }
static void clear_stencil(GLint val) { (void)val; } /* no stencil buffer allocated */
static void polygon_offset(GLfloat factor,GLfloat units) { zzglPolygonOffset(factor,units); }
static void line_width(GLfloat w) { (void)w; }
static void upload(GLenum t,GLint l,GLint fmt,GLsizei w,GLsizei h,GLint border,
                   GLenum f,GLenum type,const void *p) {
    if(l) return;
    if(f!=GL_RGBA || type!=GL_UNSIGNED_BYTE || !p || w<=0 || h<=0 || w>256 || h>256)
        Sys_Error("Texture upload %dx%d format=%x type=%x",w,h,f,type);
    int dw=w<8?8:w, dh=h<8?8:h;
    if(dw!=w || dh!=h) {
        static unsigned char enlarged[256*8*4]; /* at most one long axis */
        for(int y=0;y<dh;y++) for(int x=0;x<dw;x++)
            memcpy(enlarged+4*(y*dw+x),(const byte*)p+4*((y*h/dh)*w+x*w/dw),4);
        p=enlarged;
    }
    zzglTexImage2D(t,0,fmt,dw,dh,border,f,type,p);
    GLenum err=zzglGetError();
    if(err) Sys_Error("Level 0 upload %dx%d GL error %x",dw,dh,err);
}
static void wrap_BindTexture(GLenum target, GLuint texture) { zzglBindTexture(target, texture); }
BindTextureproc *qglBindTexture = wrap_BindTexture;
static void wrap_BlendFunc(GLenum sfactor, GLenum dfactor) { zzglBlendFunc(sfactor, dfactor); }
BlendFuncproc *qglBlendFunc = wrap_BlendFunc;
ClearColorproc *qglClearColor = zzglClearColor;
static void wrap_Clear(GLbitfield mask) { zzglClear(mask); }
Clearproc *qglClear = wrap_Clear;
ClearStencilproc *qglClearStencil = clear_stencil;
ColorMaskproc *qglColorMask = color_mask;
static void wrap_CullFace(GLenum mode) { zzglCullFace(mode); }
CullFaceproc *qglCullFace = wrap_CullFace;
static void wrap_DeleteTextures(GLsizei n, const GLuint *textures) { for (int i=0;i<n;i++) { u32 id=textures[i]; zzglDeleteTextures(1,&id); } }
DeleteTexturesproc *qglDeleteTextures = wrap_DeleteTextures;
static void wrap_DepthFunc(GLenum func) { zzglDepthFunc(func); }
DepthFuncproc *qglDepthFunc = wrap_DepthFunc;
DepthMaskproc *qglDepthMask = depth_mask;
Disableproc *qglDisable = disable_cap;
DrawElementsproc *qglDrawElements = draw;
Enableproc *qglEnable = enable_cap;
Finishproc *qglFinish = zzglFinish;
static void wrap_GenTextures(GLsizei n, GLuint *textures ) { for (int i=0;i<n;i++) { u32 id; zzglGenTextures(1,&id); textures[i]=id; } }
GenTexturesproc *qglGenTextures = wrap_GenTextures;
static void unsupported_GetBooleanv(GLenum pname, GLboolean *params) { Sys_Error("Unsupported GL call: GetBooleanv"); }
GetBooleanvproc *qglGetBooleanv = unsupported_GetBooleanv;
static GLenum wrap_GetError(void) { return zzglGetError(); }
GetErrorproc *qglGetError = wrap_GetError;
GetIntegervproc *qglGetIntegerv = get_int;
static const GLubyte * wrap_GetString(GLenum name) { return zzglGetString(name); }
GetStringproc *qglGetString = wrap_GetString;
LineWidthproc *qglLineWidth = line_width;
PolygonOffsetproc *qglPolygonOffset = polygon_offset;
static void wrap_ReadPixels(GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, GLvoid *pixels) { zzglReadPixels(x, y, width, height, format, type, pixels); }
ReadPixelsproc *qglReadPixels = wrap_ReadPixels;
static void wrap_Scissor(GLint x, GLint y, GLsizei width, GLsizei height) { zzglScissor(x, y, width, height); }
Scissorproc *qglScissor = wrap_Scissor;
static void unsupported_StencilFunc(GLenum func, GLint ref, GLuint mask) { Sys_Error("Unsupported GL call: StencilFunc"); }
StencilFuncproc *qglStencilFunc = unsupported_StencilFunc;
static void unsupported_StencilMask(GLuint mask) { Sys_Error("Unsupported GL call: StencilMask"); }
StencilMaskproc *qglStencilMask = unsupported_StencilMask;
static void unsupported_StencilOp(GLenum fail, GLenum zfail, GLenum zpass) { Sys_Error("Unsupported GL call: StencilOp"); }
StencilOpproc *qglStencilOp = unsupported_StencilOp;
TexImage2Dproc *qglTexImage2D = upload;
static void wrap_TexParameterf(GLenum target, GLenum pname, GLfloat param) { zzglTexParameterf(target, pname, param); }
TexParameterfproc *qglTexParameterf = wrap_TexParameterf;
TexParameteriproc *qglTexParameteri = tex_param;
static void wrap_TexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const GLvoid *pixels) { zzglTexSubImage2D(target, level, xoffset, yoffset, width, height, format, type, pixels); }
TexSubImage2Dproc *qglTexSubImage2D = wrap_TexSubImage2D;
static void wrap_Viewport(GLint x, GLint y, GLsizei width, GLsizei height) { zzglViewport(x, y, width, height); }
Viewportproc *qglViewport = wrap_Viewport;
static void wrap_AlphaFunc(GLenum func, GLclampf ref) { zzglAlphaFunc(func, ref); }
AlphaFuncproc *qglAlphaFunc = wrap_AlphaFunc;
Color4fproc *qglColor4f = zzglColor4f;
ColorPointerproc *qglColorPointer = color_pointer;
DisableClientStateproc *qglDisableClientState = disable_array;
EnableClientStateproc *qglEnableClientState = enable_array;
LoadIdentityproc *qglLoadIdentity = zzglLoadIdentity;
LoadMatrixfproc *qglLoadMatrixf = zzglLoadMatrixf;
static void wrap_MatrixMode(GLenum mode) { zzglMatrixMode(mode); }
MatrixModeproc *qglMatrixMode = wrap_MatrixMode;
PopMatrixproc *qglPopMatrix = zzglPopMatrix;
PushMatrixproc *qglPushMatrix = zzglPushMatrix;
static void wrap_ShadeModel(GLenum mode) { zzglShadeModel(mode); }
ShadeModelproc *qglShadeModel = wrap_ShadeModel;
TexCoordPointerproc *qglTexCoordPointer = uv_pointer;
static void wrap_TexEnvf(GLenum target, GLenum pname, GLfloat param) { zzglTexEnvf(target, pname, param); }
TexEnvfproc *qglTexEnvf = wrap_TexEnvf;
Translatefproc *qglTranslatef = zzglTranslatef;
VertexPointerproc *qglVertexPointer = vertex_pointer;
ClearDepthproc *qglClearDepth = zzglClearDepth;
DepthRangeproc *qglDepthRange = zzglDepthRange;
static void wrap_DrawBuffer(GLenum mode) { zzglDrawBuffer(mode); }
DrawBufferproc *qglDrawBuffer = wrap_DrawBuffer;
static void wrap_PolygonMode(GLenum face, GLenum mode) { zzglPolygonMode(face, mode); }
PolygonModeproc *qglPolygonMode = wrap_PolygonMode;
ArrayElementproc *qglArrayElement = element;
static void wrap_Begin(GLenum mode) { zzglBegin(mode); }
Beginproc *qglBegin = wrap_Begin;
static void wrap_ClipPlane(GLenum plane, const GLdouble *equation) { zzglClipPlane(plane,equation); }
ClipPlaneproc *qglClipPlane = wrap_ClipPlane;
Color3fproc *qglColor3f = zzglColor3f;
Color4ubvproc *qglColor4ubv = zzglColor4ubv;
Endproc *qglEnd = zzglEnd;
Orthoproc *qglOrtho = zzglOrtho;
TexCoord2fproc *qglTexCoord2f = zzglTexCoord2f;
TexCoord2fvproc *qglTexCoord2fv = zzglTexCoord2fv;
Vertex2fproc *qglVertex2f = zzglVertex2f;
Vertex3fproc *qglVertex3f = zzglVertex3f;
Vertex3fvproc *qglVertex3fv = zzglVertex3fv;
void GLimp_Init(qboolean fixed) {
    char why[80];
    if(!fixed || !zz_rix_open(Q3_W,Q3_H,why,sizeof why)) Sys_Error("GLimp_Init failed");
    glConfig.vidWidth=Q3_W; glConfig.vidHeight=Q3_H; glConfig.windowAspect=4.0f/3.0f;
    zzgl_additive_snap=!(port_option(OPTIONS)&OPT_NOSNAP);
    zzgl_set_profile(!!(port_option(OPTIONS)&OPT_PROFILE));
    glConfig.colorBits=16; glConfig.depthBits=16; glConfig.stencilBits=0;
    glConfig.numTextureUnits=1; glConfig.driverType=GLDRV_ICD;
    glConfig.hardwareType=GLHW_GENERIC; glConfig.textureCompression=TC_NONE;
    Q_strncpyz(glConfig.vendor_string,"Xanxi",sizeof glConfig.vendor_string);
    Q_strncpyz(glConfig.renderer_string,"ZZGL RasterIX / one TMU",sizeof glConfig.renderer_string);
    Q_strncpyz(glConfig.version_string,"1.1",sizeof glConfig.version_string);
    haveClampToEdge=qtrue;
    zzgl_set_alpha_textures(1);
    zzgl_set_alpha4444(1);
    gpu_begin();
}
void GLimp_EndFrame(void) { gpu_present(); }
void GLimp_Shutdown(void) {}
void GLimp_Minimize(void) {}
void GLimp_LogComment(char *s) {}
void GLimp_SetGamma(unsigned char r[256],unsigned char g[256],unsigned char b[256]) {}
