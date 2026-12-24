// Environment kit: dense bevelled voxel mesher + procedural materials + block / prop library.
#pragma once
#include "env.h"
#include <map>
#include <array>
namespace vf::envk {
enum Mt : uint8_t { M_NONE, M_STONE, M_ROCK, M_WOODX, M_WOODY, M_WOODZ, M_BARK, M_LEAF, M_GRASS, M_DIRT, M_IRON, M_TIN, M_PANE, M_LGLASS, M_FLAME, M_WAX, M_CLOTH, M_WATER, M_FRUIT, M_PLASTER, M_VOID, M_GLOWPANE, M_COUNT };
struct Vx{ uint8_t m=0,g=0; float h=0,k=1; V3 c{1}; };  // g: texels sharing a non-zero group (one stone, one board) blend into one softly rounded form
struct Grid{ int nx=0,ny=0,nz=0; float s=TX; V3 org; std::vector<Vx> v;   // org = object-space position of the low corner of voxel 0,0,0
  Grid(){} Grid(int x,int y,int z,float sc=TX,V3 o=V3(0)):nx(x),ny(y),nz(z),s(sc),org(o),v(size_t(x)*y*z){}
  bool in(int x,int y,int z)const{return x>=0&&y>=0&&z>=0&&x<nx&&y<ny&&z<nz;}
  Vx&at(int x,int y,int z){return v[(size_t(z)*ny+y)*nx+x];}
  const Vx*get(int x,int y,int z)const{if(!in(x,y,z))return nullptr;const Vx*q=&v[(size_t(z)*ny+y)*nx+x];return q->m?q:nullptr;}
  bool solid(int x,int y,int z)const{return get(x,y,z)!=nullptr;}
  void set(int x,int y,int z,Vx q){if(in(x,y,z))at(x,y,z)=q;}
  template<class F> void box(int x0,int y0,int z0,int x1,int y1,int z1,F f){for(int z=z0;z<z1;z++)for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++)if(in(x,y,z)){at(x,y,z)=f(x,y,z);}}
};
struct MO{ float b=.2f,bevel=.11f; float grooveMul=1,tiltMul=1; uint32_t seed=1; float inGrp=.30f; };
V3 instTint(uint32_t seed,float var);
struct Kit{ Scene&S; int mat[M_COUNT]; std::map<std::string,std::vector<int>> ids; std::map<std::string,V3> cullDummy; size_t tris=0;
  Kit(Scene&S);
  using Gen=std::function<Mesh(uint32_t seed)>;
  void need(const std::vector<std::string>& names); // builds all named library meshes (all variants) in parallel
  int get(const std::string&n,uint32_t r);          // variant r%count
  int put(const std::string&n,Xf x,uint32_t seed,V3 tint=V3(1)){return S.add(get(n,seed),x,seed,tint);}
  int tile(const std::string&n,int x,int y,int z,V3 off=V3(0)){if(!ids.count(n))need({n});uint32_t s=hash3(x,y,z,901);return S.add(ids[n][((z%6+6)%6)*6+(x%6+6)%6],translate(V3(x+.5f,y+.5f,z+.5f)+off),s,instTint(s,.035f));} // continuous 6x6 ground tile
  // block at integer cell (x,y,z) occupying [x,x+1]..; rot: -1 random yaw, -2 random any-axis
  int block(const std::string&n,int x,int y,int z,int rot=-1,V3 off=V3(0),float tintVar=.12f);
};
constexpr float T32=1.f/32;
Mesh voxMesh(const Grid&g,const int*mat,MO o={});
void append(Mesh&a,const Mesh&b,const Xf&x=Xf());
struct GenDef{int count;std::function<Mesh(uint32_t seed,const int*mat)> f;};
std::map<std::string,GenDef>& library();
struct Reg{Reg(const char*n,int c,std::function<Mesh(uint32_t,const int*)> f){library()[n]={c,f};}};
// helpers
inline float H(int x,int y,int z,uint32_t s){return h01(hash3(x,y,z,s));}
inline float Hs(uint32_t s){return h01(hashu(s*2654435761u+17));}
inline V3 pal(const V3*p,int n,float t){int i=std::min(n-1,std::max(0,int(t*n)));return p[i];}
inline Vx vx(uint8_t m,V3 c,float h=0,float k=1){Vx q;q.m=m;q.c=c;q.h=h;q.k=k;return q;}
Vx woodVx(int along,int row,int layer,uint32_t s,V3 base,uint8_t mt); // one wood texel with grain
Mesh flameMesh(const int*mat,float s,int hgt,uint32_t seed);
void clearFx(Scene&);
struct BlockMap{ std::map<std::array<int,3>,std::pair<std::string,int>> m; // sparse block world with hidden-block removal
  void set(int x,int y,int z,const std::string&n,int rot=-1){m[{x,y,z}]={n,rot};} void del(int x,int y,int z){m.erase({x,y,z});}
  bool has(int x,int y,int z)const{return m.count({x,y,z})>0;}
  void emit(Kit&k,V3 off=V3(0),std::function<bool(int,int,int)> keep=nullptr,std::function<V3(int,int,int)> jitter=nullptr,std::function<V3(int,int,int)> tint=nullptr); };
int addLantern(Kit&k,Anchors&A,V3 p,float power,V3 col,float scl,float yaw,uint32_t seed);
void hangChain(Kit&k,V3 from,float len);
bool fullBlock(const std::string&);
V3 instTint(uint32_t seed,float var);
}
