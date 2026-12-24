// Ray tracing back ends for gpu_kernels.h
namespace core {
#ifdef VF_DEVICE // ---- OptiX
extern "C" __constant__ __align__(16) char vfLP[sizeof(GParams)];
#define LP (*(const GParams*)vfLP)
#ifndef VF_SER
#define VF_SER 1  // 1: regroup bounced rays by material before shading them
#endif
VF_FN float3 f3(V3 v){return make_float3(v.x,v.y,v.z);}
VF_FN bool traceHit(V3 o,V3 d,float tn,float tf,unsigned mask,GHit&h,bool scattered){
  optixTraverse((OptixTraversableHandle)LP.top,f3(o),f3(d),tn,tf,0.f,OptixVisibilityMask(mask),OPTIX_RAY_FLAG_DISABLE_ANYHIT|OPTIX_RAY_FLAG_DISABLE_CLOSESTHIT,0,1,0);
#if VF_SER
  if(scattered){unsigned key=63;if(optixHitObjectIsHit()){const GMesh&m=LP.mesh[LP.cur.inst[optixHitObjectGetInstanceId()].mesh];key=m.M?std::min((unsigned)m.M[optixHitObjectGetPrimitiveIndex()],62u):0;}optixReorder(key,6);}
#endif
  if(!optixHitObjectIsHit())return false;h.inst=optixHitObjectGetInstanceId();h.prim=optixHitObjectGetPrimitiveIndex();h.u=__uint_as_float(optixHitObjectGetAttribute_0());h.v=__uint_as_float(optixHitObjectGetAttribute_1());h.t=optixHitObjectGetRayTmax();return true;}
VF_FN bool traceOccluded(V3 o,V3 d,float tn,float tf){optixTraverse((OptixTraversableHandle)LP.top,f3(o),f3(d),tn,tf,0.f,OptixVisibilityMask(4),OPTIX_RAY_FLAG_DISABLE_ANYHIT|OPTIX_RAY_FLAG_DISABLE_CLOSESTHIT|OPTIX_RAY_FLAG_TERMINATE_ON_FIRST_HIT,0,1,0);return optixHitObjectIsHit();}
VF_FN void runMaterial(int id,const Material&M,const ShadeIn&in,Surf&s); // generated: a switch over the registered materials
#else // ---- Embree
static GParams LP;static RTCScene emuTop;static const std::vector<MatFn>*emuFns;
static bool traceHit(V3 o,V3 d,float tn,float tf,unsigned mask,GHit&h,bool){alignas(16) RTCRayHit r;r.ray={o.x,o.y,o.z,tn,d.x,d.y,d.z,0,tf,mask,0,0};r.hit.geomID=GNONE;r.hit.instID[0]=GNONE;rtcIntersect1(emuTop,&r);if(r.hit.geomID==GNONE)return false;h.inst=r.hit.instID[0];h.prim=r.hit.primID;h.u=r.hit.u;h.v=r.hit.v;h.t=r.ray.tfar;return true;}
static bool traceOccluded(V3 o,V3 d,float tn,float tf){alignas(16) RTCRay r={o.x,o.y,o.z,tn,d.x,d.y,d.z,0,tf,4,0,0};rtcOccluded1(emuTop,&r);return r.tfar<0;}
static inline void runMaterial(int id,const Material&M,const ShadeIn&in,Surf&s){if(id>=0)(*emuFns)[id](M,in,s);else plainMaterial(M,in,s);}
#endif
}
