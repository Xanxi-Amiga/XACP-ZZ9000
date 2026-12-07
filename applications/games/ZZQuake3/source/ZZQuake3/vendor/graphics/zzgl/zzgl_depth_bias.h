/* RasterIX Z16 depth bias, from ZZGraphics-Dev 89c28ff.
 * SPDX-License-Identifier: 0BSD
 */
#ifndef ZZGL_DEPTH_BIAS_H
#define ZZGL_DEPTH_BIAS_H
static inline float zzgl_absf(float x) { return x < 0.0f ? -x : x; }
static inline float zzgl_depth_bias(float x0,float y0,float z0,
                                     float x1,float y1,float z1,
                                     float x2,float y2,float z2,
                                     float factor,float units)
{
    float dx1=x1-x0,dy1=y1-y0,dx2=x2-x0,dy2=y2-y0;
    float dz1=z1-z0,dz2=z2-z0,det=dx1*dy2-dy1*dx2;
    float slope=0.0f;
    if(det>1.0e-12f || det< -1.0e-12f) {
        float sx=(dz1*dy2-dz2*dy1)/det;
        float sy=(dx1*dz2-dx2*dz1)/det;
        slope=zzgl_absf(sx)>zzgl_absf(sy)?zzgl_absf(sx):zzgl_absf(sy);
    }
    return factor*slope+units*(1.0f/65535.0f);
}
static inline float zzgl_depth_clamp(float z)
{
    return z<0.0f?0.0f:z>1.0f?1.0f:z;
}
#endif
