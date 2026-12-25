// VOXFILM - shared contract between renderer core, assets and shots.
// Units: 1.0 = one block (1 m) = 16 texels.  +Y up. Right-handed.  Linear RGB everywhere.
// The GPU renderer compiles this header and every *_mats.h for the graphics card too (VF_DEVICE), so materials are written once.
#pragma once
#ifdef VF_DEVICE
#include "gpu_std.h"
#else
#include <cmath>
#include <cstdint>
#include <vector>
#include <string>
#include <functional>
#include <algorithm>
#define VF_TABLE static const   // for constant lookup tables in material headers
#endif
namespace vf {
constexpr float PI=3.14159265358979f; constexpr float TX=1.f/16.f; constexpr int FPS=24;
struct V3{ float x=0,y=0,z=0; constexpr V3(){} constexpr V3(float a):x(a),y(a),z(a){} constexpr V3(float a,float b,float c):x(a),y(b),z(c){}
#ifdef VF_DEVICE
  float&operator[](int i){return i==0?x:i==1?y:z;} float operator[](int i)const{return i==0?x:i==1?y:z;} };  // keeps vectors in registers
#else
  float&operator[](int i){return (&x)[i];} float operator[](int i)const{return (&x)[i];} };
#endif
inline V3 operator+(V3 a,V3 b){return{a.x+b.x,a.y+b.y,a.z+b.z};} inline V3 operator-(V3 a,V3 b){return{a.x-b.x,a.y-b.y,a.z-b.z};}
inline V3 operator*(V3 a,V3 b){return{a.x*b.x,a.y*b.y,a.z*b.z};} inline V3 operator*(V3 a,float s){return{a.x*s,a.y*s,a.z*s};}
inline V3 operator*(float s,V3 a){return a*s;} inline V3 operator/(V3 a,float s){return a*(1.f/s);} inline V3 operator-(V3 a){return{-a.x,-a.y,-a.z};}
inline V3&operator+=(V3&a,V3 b){a=a+b;return a;} inline V3&operator*=(V3&a,V3 b){a=a*b;return a;}
inline float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;} inline V3 cross(V3 a,V3 b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float length(V3 a){return std::sqrt(dot(a,a));} inline V3 normalize(V3 a){float l=length(a);return l>0?a/l:V3(0,1,0);}
inline float clampf(float x,float a,float b){return x<a?a:(x>b?b:x);} inline float lerp(float a,float b,float t){return a+(b-a)*t;}
inline V3 lerp(V3 a,V3 b,float t){return a+(b-a)*t;} inline float lum(V3 c){return .2126f*c.x+.7152f*c.y+.0722f*c.z;}
inline float smooth(float a,float b,float x){float t=clampf((x-a)/(b-a),0,1);return t*t*(3-2*t);}  // smoothstep, use for easing
// ---- affine transform: columns X,Y,Z and translation T
struct Xf{ V3 X{1,0,0},Y{0,1,0},Z{0,0,1},T{0,0,0};
  V3 p(V3 a)const{return X*a.x+Y*a.y+Z*a.z+T;} V3 v(V3 a)const{return X*a.x+Y*a.y+Z*a.z;} };
inline Xf operator*(const Xf&a,const Xf&b){Xf r;r.X=a.v(b.X);r.Y=a.v(b.Y);r.Z=a.v(b.Z);r.T=a.p(b.T);return r;}
inline Xf translate(V3 t){Xf r;r.T=t;return r;} inline Xf scale(V3 s){Xf r;r.X={s.x,0,0};r.Y={0,s.y,0};r.Z={0,0,s.z};return r;}
inline Xf rotX(float a){float c=std::cos(a),s=std::sin(a);Xf r;r.Y={0,c,s};r.Z={0,-s,c};return r;}   // radians
inline Xf rotY(float a){float c=std::cos(a),s=std::sin(a);Xf r;r.X={c,0,-s};r.Z={s,0,c};return r;}
inline Xf rotZ(float a){float c=std::cos(a),s=std::sin(a);Xf r;r.X={c,s,0};r.Y={-s,c,0};return r;}
inline Xf inverse(const Xf&m){V3 a=m.X,b=m.Y,c=m.Z;V3 r0=cross(b,c),r1=cross(c,a),r2=cross(a,b);float d=1.f/dot(a,r0);r0=r0*d;r1=r1*d;r2=r2*d;
  Xf r;r.X={r0.x,r1.x,r2.x};r.Y={r0.y,r1.y,r2.y};r.Z={r0.z,r1.z,r2.z};r.T=-r.v(m.T);return r;}
// ---- deterministic hash / noise (stateless; never use rand())
inline uint32_t hashu(uint32_t x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;x^=x>>16;return x;}
inline uint32_t hash3(int x,int y,int z,uint32_t s=0){return hashu(uint32_t(x)*73856093U^hashu(uint32_t(y)*19349663U^hashu(uint32_t(z)*83492791U^s)));}
inline float h01(uint32_t h){return (h>>8)*(1.f/16777216.f);}
float noise3(V3 p,uint32_t seed=0);            // smooth value noise 0..1
float fbm3(V3 p,int oct,uint32_t seed=0);      // 0..1
#ifdef VF_DEVICE
#define VF_NOISE inline
#include "noise.inl"
#endif
// ---- lights, environment
enum LightType{ L_SPHERE, L_SUN, L_SPOT };
struct Light{ LightType type=L_SPHERE; V3 pos,dir{0,-1,0}; float radius=.1f; /*sphere radius, or angular radius (rad) for SUN*/
  V3 power{1}; /*sphere/spot: radiant intensity (W/sr) ; sun: irradiance*/ float cosIn=.9f,cosOut=.8f; float volume=1; /*fog in-scatter multiplier, 0=skip*/
  bool shadowMap=true; /*used for fog light shafts*/ bool on=true; };
struct Env{ V3 zenith{.004f,.007f,.016f},horizon{.012f,.018f,.034f}; float stars=1; V3 moonDir{.3f,.6f,.2f}; float moonSize=.035f; V3 moonCol{0}; /*visible disc radiance*/
  float fog=.02f, fogHeight=6, fogBase=0; V3 fogAlbedo{.8f,.85f,1}; float fogAniso=.35f; V3 fogAmbient{.004f,.006f,.012f}; float fogNoise=.5f; V3 wind{.15f,0,.05f}; };
// ---- cel shading: flat tones with hard shadow edges, and ink lines. Off by default; set S.cel.on=true in build(). `style=cel|real` on the command line overrides it.
struct Cel{ bool on=false; int bands=3; /*lit tones above the shadow tone, 1 = plain two-tone*/ float key=.95f; /*brightness of the top tone*/ V3 shadow{.13f,.14f,.24f}; /*light left in shadow, in final picture brightness*/
  float gi=.8f; /*bounced light from the path tracer, 0 = none: flattest and fastest*/ float sat=1.2f, highlight=.8f; float detail=.045f; /*relief and texture smaller than this many blocks is smoothed away*/
  float line=3.2f; /*outline width in pixels at 1080 across, 0 = none*/ float crease=1; /*strength of lines on inner folds*/ float lineNear=5; /*distance in blocks where lines have that width; further away they thin out*/ V3 ink{.010f,.008f,.016f}; };
// ---- materials: procedural, evaluated at every hit. No bitmap textures anywhere.
struct Surf{ V3 albedo{.5f}; V3 N; float rough=.8f; float f0=.04f; float metal=0; V3 emit{0}; float sss=0; float coat=0; float ink=1; /*cel shading: 0 = no ink lines on this surface, for grass and leaves*/ };
struct ShadeIn{ V3 P,N;            // OBJECT space position (blocks) and geometric/smooth normal
  V3 wP; V3 col; float cav;        // world pos, vertex colour (default 1), vertex cavity/param (default 1)
  uint32_t seed; V3 tint; float footprint; // instance seed & tint; approx pixel size at hit in blocks (use to fade tiny detail)
  float t; };                      // time in shot, seconds
struct Material; using MatFn=void(*)(const Material&,const ShadeIn&,Surf&); // write Surf (N is prefilled; perturb in object space)
struct Material{ MatFn fn=nullptr; V3 a{.5f},b{.3f},c{.2f}; float rough=.8f,f0=.04f,metal=0,emit=0,p0=0,p1=0,p2=0,p3=0; uint32_t seed=0; };
// Put materials in a header named *_mats.h (in engine/, kits/ or the shots folder) as inline functions and list each one with
// VF_MATERIAL(name) at the end, outside any namespace: that is what lets the GPU renderer use them. See kits/env_mats.h.
#ifdef VF_DEVICE
#define VF_MATERIAL(fn)
#else
struct GpuMat{ MatFn fn; std::string name,file; };
std::vector<GpuMat>& gpuMaterials();
struct RegMaterial{ RegMaterial(MatFn f,const char*n,const char*file){for(auto&m:gpuMaterials())if(m.fn==f)return;gpuMaterials().push_back({f,n,file});} };
#define VF_CAT2(a,b) a##b
#define VF_CAT(a,b) VF_CAT2(a,b)
#define VF_MATERIAL(fn) static vf::RegMaterial VF_CAT(vfRegMat_,__COUNTER__)(fn,#fn,__FILE__);
// ---- geometry
struct Mesh{ std::vector<V3> P,N; std::vector<uint32_t> I; std::vector<uint16_t> M; /*per-triangle material id*/
  std::vector<V3> C; std::vector<float> K; /*optional per-vertex colour / param*/ };
struct Instance{ int mesh=-1; Xf xf,prev; uint32_t seed=0; V3 tint{1}; bool visible=true; bool camVisible=true; bool shadow=true; };
struct Camera{ V3 pos{0,2,6},target{0,1,0}; float roll=0,fovY=50*PI/180; float focus=0; /*0 = distance to target*/ float aperture=.0f; /*lens radius, blocks*/ };
struct Post{ float exposure=1, vignette=.35f, grain=.035f, bloom=.06f, fade=1; /*multiplies final image*/ V3 lift{0},gain{1}; float sat=1, contrast=1, chroma=0; };
struct Scene{ std::vector<Mesh> meshes; std::vector<Material> mats; std::vector<Instance> inst; std::vector<Light> lights; Env env; Camera cam; Post post; Cel cel;
  int addMat(Material m){mats.push_back(m);return int(mats.size())-1;}
  int addMesh(Mesh m){meshes.push_back(std::move(m));return int(meshes.size())-1;}
  int add(int mesh,Xf x,uint32_t seed=0,V3 tint=V3(1)){Instance i;i.mesh=mesh;i.xf=i.prev=x;i.seed=seed;i.tint=tint;inst.push_back(i);return int(inst.size())-1;}
  int addLight(Light l){lights.push_back(l);return int(lights.size())-1;} };
// Meshes are immutable after build. Everything that moves is a rigid (or scaled) Instance: animate() only edits inst[].xf/visible, lights, env, cam, post.
struct Shot{ std::string id; float dur=3; std::function<void(Scene&)> build; std::function<void(Scene&,float t)> animate; /*pure function of t*/ };
std::vector<Shot>& shots();                    // registry
struct RegShot{ RegShot(Shot s){shots().push_back(std::move(s));} };
#endif
}
