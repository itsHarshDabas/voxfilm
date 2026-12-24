// Voxel-chip mesh kit for characters. Every exposed voxel face becomes a bevelled, slightly raised chip (18 triangles).
// Positions are given in "p" units (1 p = 1/64 block). Watertight across coplanar, convex and concave neighbours.
#pragma once
#include "vf.h"
#include <array>
namespace vf{ namespace ck{
constexpr float PX=1.f/64.f;
constexpr uint8_t GHOST=255;  // occupies space (hides neighbours' faces) but is not meshed itself
struct Vox{ uint8_t m=0;      // 0 empty, else 1 + index into material table
  V3 c{1};                    // baked colour
  float r=0;                  // chip raise in cells (-.4 .. .5)
  uint32_t g=0;               // group: neighbours sharing a non-zero group fuse into one smooth chip (strands, teeth, planks)
  float gr=.10f; };           // groove depth in cells
inline float hsh(int a,int b=0,int c=0,uint32_t s=0){return h01(hash3(a,b,c,s));}
inline float hs(int a,int b=0,int c=0,uint32_t s=0){return hsh(a,b,c,s)*2-1;}
inline int ifl(float x){return (int)std::floor(x);}
inline bool in(float x,float a,float b){return x>a&&x<b;}
inline bool inb(V3 p,V3 a,V3 b){return p.x>a.x&&p.x<b.x&&p.y>a.y&&p.y<b.y&&p.z>a.z&&p.z<b.z;}
inline float maxc(V3 v){return std::max(v.x,std::max(v.y,v.z));}
inline V3 vabs(V3 v){return{std::fabs(v.x),std::fabs(v.y),std::fabs(v.z)};}
inline float sdBox(V3 p,V3 c,V3 h,float r=0){V3 q=vabs(p-c)-h+V3(r);V3 m{std::max(q.x,0.f),std::max(q.y,0.f),std::max(q.z,0.f)};return length(m)+std::min(maxc(q),0.f)-r;}
struct NoWarp{ V3 operator()(V3 p)const{return p;} };
template<class F,class W=NoWarp> void voxelize(Mesh&M,V3 lo,V3 hi,float h,F fn,const std::vector<int>&mt,float bevel=.2f,W warp=W(),bool warped=!std::is_same<W,NoWarp>::value){
  int nx=(int)std::ceil((hi.x-lo.x)/h-1e-3f),ny=(int)std::ceil((hi.y-lo.y)/h-1e-3f),nz=(int)std::ceil((hi.z-lo.z)/h-1e-3f);
  int sx=nx+2,sy=ny+2,sz=nz+2; std::vector<Vox> G(size_t(sx)*sy*sz);
  auto id=[&](int x,int y,int z){return (size_t(z+1)*sy+(y+1))*sx+(x+1);};
  #pragma omp parallel for schedule(dynamic,1)
  for(int z=0;z<nz;z++)for(int y=0;y<ny;y++)for(int x=0;x<nx;x++)G[id(x,y,z)]=fn(V3(lo.x+(x+.5f)*h,lo.y+(y+.5f)*h,lo.z+(z+.5f)*h));
  auto at=[&](std::array<int,3> q)->const Vox&{return G[id(q[0],q[1],q[2])];};
  float b=bevel,rho=.3f*b; size_t v0=M.P.size();
  for(int z=0;z<nz;z++)for(int y=0;y<ny;y++)for(int x=0;x<nx;x++){ const Vox&c=G[id(x,y,z)]; if(!c.m||c.m==GHOST)continue;
    for(int ax=0;ax<3;ax++)for(int s=-1;s<=1;s+=2){ std::array<int,3> q={x,y,z},o=q;o[ax]+=s; if(at(o).m)continue;
      int U=(ax+1)%3,V=(ax+2)%3; V3 n(0);n[ax]=(float)s; float ed[4],off[4],ko[4];int cls[4]; float kk[4];
      for(int e=0;e<4;e++){int a=e<2?U:V,sg=(e&1)?1:-1;auto A=q,B=o;A[a]+=sg;B[a]+=sg;const Vox&vA=at(A),&vB=at(B); // cls 0 flat-diff 1 flat-same 2 convex 3 concave
        if(vB.m&&vA.m){cls[e]=3;ed[e]=0;off[e]=0;kk[e]=0;ko[e]=.3f;}
        else if(vA.m){ if(c.g&&c.g==vA.g){cls[e]=1;ed[e]=0;off[e]=c.r;kk[e]=0;ko[e]=1;} else {float g=.5f*(c.gr+vA.gr);cls[e]=0;ed[e]=0;off[e]=-g;kk[e]=clampf((c.r+g)/b,-1.2f,1.2f);ko[e]=clampf(1-g*7,.25f,1);} }
        else {cls[e]=2;ed[e]=-rho;off[e]=-rho;kk[e]=1;ko[e]=1.25f;} }
      // evaluate the 4 lattice corners first so that fully fused borders need no subdivision
      V3 cd[4];float ck_[4];bool cs[4];
      for(int e=0;e<4;e++){ int su=(e&1)?1:-1,sv=(e&2)?1:-1,eu=e&1,ev=2+(e>>1);V3 D(0);int cnt=0;bool same=true;uint32_t g0=c.g;float gsum=0;
          for(int m=0;m<8;m++){auto C=q;if(m&1)C[U]+=su;if(m&2)C[V]+=sv;if(m&4)C[ax]+=s;const Vox&vc=at(C);if(!vc.m)continue;cnt++;gsum+=vc.gr;V3 d(0);d[U]=(m&1)?(float)su:-(float)su;d[V]=(m&2)?(float)sv:-(float)sv;d[ax]=(m&4)?(float)s:-(float)s;D+=d;if(!g0||vc.g!=g0)same=false;}
          bool flat=cnt==4&&std::fabs(D[ax])>3.5f; V3 dsp(0);
          if(flat)dsp[ax]=same?c.r*s:-(gsum/cnt)*s; else { static const float wt[9]={0,.4f,.15f,.1f,.05f,.03f,0,0,0};float w=wt[cnt]*b*(cnt==2&&!same?1.35f:1.f);dsp=D*w; }
          cd[e]=dsp;cs[e]=flat&&same;ck_[e]=std::min(ko[eu],ko[ev]); }
      int ui[4],vi[4],nu=0,nv=0; ui[nu++]=0;if(!(cls[0]==1&&cs[0]&&cs[2]))ui[nu++]=1;if(!(cls[1]==1&&cs[1]&&cs[3]))ui[nu++]=2;ui[nu++]=3;
      // along a strand (both u edges fused with only edge grooves in v) no u subdivision is needed either
      vi[nv++]=0;if(!(cls[2]==1&&cs[0]&&cs[1]))vi[nv++]=1;if(!(cls[3]==1&&cs[2]&&cs[3]))vi[nv++]=2;vi[nv++]=3;
      auto str=[&](int e0,int c0,int c1){return cls[e0]==1&&std::fabs(cd[c0][ax]*s-cd[c1][ax]*s)<9;}; // fused edge
      if(nu==4&&cls[0]==1&&cls[1]==1){nu=2;ui[1]=3;} if(nv==4&&cls[2]==1&&cls[3]==1&&nu>2){nv=2;vi[1]=3;} (void)str;
      uint32_t base=(uint32_t)M.P.size();
      for(int jj=0;jj<nv;jj++)for(int ii=0;ii<nu;ii++){ int i=ui[ii],j=vi[jj]; bool iu=(i==1||i==2),jv=(j==1||j==2);int eu=i<2?0:1,ev=j<2?2:3;float du=i==0?0:i==1?b:i==2?1-b:1,dv=j==0?0:j==1?b:j==2?1-b:1,w=c.r,K=1;V3 N=n;V3 tu(0),tv(0);tu[U]=eu?1.f:-1.f;tv[V]=ev==3?1.f:-1.f;
        if(iu&&jv){}
        else if(!iu&&jv){ w=off[eu]; if(cls[eu]==2)du+=(eu?-1:1)*rho; N=n+tu*kk[eu];K=ko[eu]; }
        else if(iu&&!jv){ w=off[ev]; if(cls[ev]==2)dv+=(ev==3?-1:1)*rho; N=n+tv*kk[ev];K=ko[ev]; }
        else { int e=eu+(ev-2)*2; du+=cd[e][U];dv+=cd[e][V];w=cd[e][ax]*s;N=n+tu*kk[eu]+tv*kk[ev];K=ck_[e]; }
        V3 p;p[U]=lo[U]+(q[U]+du)*h;p[V]=lo[V]+(q[V]+dv)*h;p[ax]=lo[ax]+(q[ax]+(s>0?1.f:0.f))*h+s*w*h;
        M.P.push_back(p);M.N.push_back(normalize(N));M.C.push_back(c.c);M.K.push_back(K); }
      for(int j=0;j<nv-1;j++)for(int i=0;i<nu-1;i++){uint32_t a=base+j*nu+i,b1=a+1,c1=a+nu+1,d=a+nu; // choose diagonal so corner patches are symmetric
        bool lo_=ui[i]==0,hi_=ui[i+1]==3,lv=vi[j]==0,hv=vi[j+1]==3;bool alt=!((lo_&&hv&&!hi_&&!lv)||(hi_&&lv&&!lo_&&!hv));uint32_t t[6];if(alt){t[0]=a;t[1]=b1;t[2]=c1;t[3]=a;t[4]=c1;t[5]=d;}else{t[0]=a;t[1]=b1;t[2]=d;t[3]=b1;t[4]=c1;t[5]=d;}
        if(s<0){std::swap(t[1],t[2]);std::swap(t[4],t[5]);}for(uint32_t kk_:t)M.I.push_back(kk_);uint16_t mm=(uint16_t)mt[c.m-1];M.M.push_back(mm);M.M.push_back(mm);}
    }}
  size_t v1=M.P.size();
  if(warped){
    #pragma omp parallel for schedule(static)
    for(size_t i=v0;i<v1;i++){V3 p=M.P[i];const float e=.05f;V3 q=warp(p),a=(warp(p+V3(e,0,0))-q)/e,b2=(warp(p+V3(0,e,0))-q)/e,c=(warp(p+V3(0,0,e))-q)/e;V3 n=M.N[i];n=cross(b2,c)*n.x+cross(c,a)*n.y+cross(a,b2)*n.z;M.P[i]=q;M.N[i]=normalize(n);} }
  for(size_t i=v0;i<v1;i++)M.P[i]=M.P[i]*PX;
}
inline void append(Mesh&A,const Mesh&B,const Xf&x){uint32_t o=(uint32_t)A.P.size();Xf iv=inverse(x);for(auto&p:B.P)A.P.push_back(x.p(p));for(auto&n:B.N)A.N.push_back(normalize(V3(dot(iv.X,n),dot(iv.Y,n),dot(iv.Z,n))));
  for(auto&c:B.C)A.C.push_back(c);for(auto&k:B.K)A.K.push_back(k);for(auto i:B.I)A.I.push_back(i+o);for(auto m:B.M)A.M.push_back(m);}
inline Xf tp(float x,float y,float z){return translate(V3(x,y,z)*PX);} // translate in p
inline Xf eul(V3 r){return rotY(r.y)*rotX(r.x)*rotZ(r.z);}
// orthonormal frame with Y=yd, Z as close as possible to zd
inline Xf frameYZ(V3 yd,V3 zd,V3 T){Xf r;r.Y=normalize(yd);V3 z=zd-r.Y*dot(zd,r.Y);if(length(z)<1e-4f){z=std::fabs(r.Y.x)<.9f?V3(1,0,0):V3(0,0,1);z=z-r.Y*dot(z,r.Y);}r.Z=normalize(z);r.X=cross(r.Y,r.Z);r.T=T;return r;}
// materials
enum MatId{ MT_SKIN,MT_CLOTH,MT_HAIR,MT_SCLERA,MT_IRIS,MT_WET,MT_PORC,MT_TEETH,MT_FLESH,MT_LEATHER,MT_METAL,MT_BONE,MT_NAIL,MT_COUNT };
std::vector<int> addCharMats(Scene&S);   // returns ids indexed by MatId (adds once per scene; looks for existing ones)
}}
