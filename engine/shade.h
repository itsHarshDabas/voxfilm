// Shading shared by the CPU and GPU renderers: surface set-up, direct light, sky, sampling helpers. One source, one look.
#pragma once
#include "vf.h"
namespace core {
using namespace vf;
// ---- camera
struct Cam{ V3 o,fw,rt,up; float th=1,asp=1; int W=1,H=1; float focus=1,aperture=0;
  V3 dir(float px,float py)const{ // un-normalised, |dot(dir,fw)|==1  => P=o+dir*z
    return fw+rt*((px/W*2-1)*th*asp)+up*((1-py/H*2)*th); }
  bool proj(V3 P,float&px,float&py,float&z)const{V3 d=P-o;z=dot(d,fw);if(z<1e-3f){px=py=-1e6f;return false;}float iz=1/z;px=(dot(d,rt)*iz/(th*asp)+1)*.5f*W;py=(1-dot(d,up)*iz/th)*.5f*H;return true;} };
inline uint32_t packN(V3 n,float r){auto q=[](float x){return (uint32_t)(clampf(x*.5f+.5f,0,1)*255+.5f);};return q(n.x)|q(n.y)<<8|q(n.z)<<16|(uint32_t)(clampf(r,0,1)*255+.5f)<<24;}
inline V3 unpackN(uint32_t u){return V3((u&255)/127.5f-1,(u>>8&255)/127.5f-1,(u>>16&255)/127.5f-1);}
// ---- surfaces
struct SP{ V3 P,Ng,N,V; V3 A,F0; float rough,coat,sss,NoV; V3 emit; float eps; V3 Ns; float ink; /*mesh normal without bumps, ink strength: for cel.h*/ };
struct Rng{uint32_t s;float operator()(){s=hashu(s+0x9e3779b9u);return h01(s);}};
inline float fr(float x){return x-std::floor(x);}
inline V3 onb(V3 n,V3&b){float s=n.z>=0?1.f:-1.f;float a=-1/(s+n.z),c=n.x*n.y*a;b=V3(c,s+n.y*n.y*a,-n.y);return V3(1+s*n.x*n.x*a,s*c,-s*n.x);}
inline V3 cosHemi(V3 n,float u,float v){float a=2*PI*u,z=1-2*v,q=std::sqrt(std::max(0.f,1-z*z));V3 d=n+V3(q*std::cos(a),q*std::sin(a),z)*.9995f;return normalize(d);}
inline float mx(V3 a){return std::max(a.x,std::max(a.y,a.z));}
inline V3 schlick(V3 f0,float c){float k=1-c;k=k*k*k*k*k;return f0+(V3(1)-f0)*k;}
inline V3 envBRDF(V3 f0,float r,float nv){float x=1-r,y=-.0275f*r+.0425f,z=-.572f*r+1.04f,w=.022f*r-.04f;float a=std::min(x*x,std::exp2(-9.28f*nv))*x+y;return f0*std::max(0.f,-1.04f*a+z)+V3(std::max(0.f,1.04f*a+w));}
// Finishes a hit once its attributes are fetched: runs the material, brings the normal to world space, clamps. ng = object space geometric normal, iv = inverse instance transform
template<class Eval> inline void shadePoint(const Material&M,Eval&&eval,const ShadeIn&in,V3 ng,const Xf&iv,V3 D,SP&s){
  Surf q;q.N=in.N;q.rough=M.rough;q.f0=M.f0;q.metal=M.metal;eval(M,in,q);
  auto nw=[&](V3 n){return normalize(V3(dot(iv.X,n),dot(iv.Y,n),dot(iv.Z,n)));};V3 n=nw(q.N),g=nw(ng);if(dot(g,D)>0)g=-g;if(dot(n,g)<0)n=n-g*(2*dot(n,g));
  s.Ns=nw(in.N);if(dot(s.Ns,g)<0)s.Ns=g;s.ink=clampf(q.ink,0,1);V3 V=-D;float nv=dot(n,V);if(nv<.02f){n=normalize(n+V*(.02f-nv+.01f));nv=std::max(dot(n,V),.01f);}
  s.P=in.wP;s.Ng=g;s.N=n;s.V=V;s.NoV=nv;V3 al(clampf(q.albedo.x,0,.96f),clampf(q.albedo.y,0,.96f),clampf(q.albedo.z,0,.96f));float me=clampf(q.metal,0,1);s.A=al*(1-me);s.F0=lerp(V3(clampf(q.f0,0,1)),al,me);
  s.rough=clampf(q.rough,.045f,1);s.coat=clampf(q.coat,0,1);s.sss=clampf(q.sss,0,1);s.emit=q.emit;s.eps=4e-4f+2e-6f*(std::fabs(in.wP.x)+std::fabs(in.wP.y)+std::fabs(in.wP.z));
  if(!(s.A.x>=0&&s.A.y>=0&&s.A.z>=0))s.A=V3(0);if(!(s.emit.x+s.emit.y+s.emit.z>=0))s.emit=V3(0);if(!(s.N.x*s.N.x<=1.1f))s.N=g;}
inline void plainMaterial(const Material&M,const ShadeIn&in,Surf&q){q.albedo=M.a*in.tint*in.col;q.emit=M.a*M.emit;} // materials without a function
// unshadowed contribution of one light: D = diffuse radiance / albedo, S = specular radiance
template<class Lt> inline bool lightC(const Lt&l,const SP&s,V3&D,V3&S,bool spec){V3 Lv;float sinA,sc=1;V3 L;if(l.type==L_SUN){L=-l.dir;Lv=L;sinA=l.sinA;}else{Lv=l.pos-s.P;float d2=dot(Lv,Lv);float r2=l.radius*l.radius;float d=std::sqrt(d2)+1e-9f;L=Lv/d;sinA=std::min(l.radius/d,.95f);sc=1/std::max(d2,r2);
    if(l.type==L_SPOT){float c=-dot(L,l.dir);if(c<=l.cosOut)return false;sc*=smooth(l.cosOut,l.cosIn,c);}Lv=L;}
  float nl=dot(s.N,L);if(s.sss<=0&&(nl<=-sinA||dot(s.Ng,L)<=-sinA))return false;V3 E=l.power*sc;float nd=nl>sinA?nl:nl>-sinA?(nl+sinA)*(nl+sinA)/(4*sinA):0;
  if(s.sss>0){V3 w=V3(.55f,.30f,.22f)*s.sss;V3 o;for(int k=0;k<3;k++){float q=(nl+w[k])/((1+w[k])*(1+w[k]));o[k]=std::max(q,0.f);}float gg=dot(s.Ng,L);if(mx(o)<=0||gg<-.45f)return false;D=E*lerp(V3(nd),o,std::min(1.f,s.sss*1.5f))*(1/PI);}else D=E*(nd/PI);
  S=V3(0);if(spec&&nd>0){V3 Rf=s.N*(2*dot(s.N,s.V))-s.V;V3 c=Rf*dot(L,Rf)-L;float cl=length(c);V3 Ls=normalize(L+c*std::min(1.f,sinA/std::max(cl,1e-5f)));V3 H=normalize(Ls+s.V);float nh=clampf(dot(s.N,H),0,1),vh=clampf(dot(s.V,H),0,1),nls=std::max(dot(s.N,Ls),.0f);
    float a=s.rough*s.rough,ap=std::min(1.f,a+sinA*.5f);float a2=ap*ap,dd=nh*nh*(a2-1)+1;float Dg=a2/(PI*dd*dd)*(a/ap)*(a/ap);float k=(s.rough+1)*(s.rough+1)*.125f;float Vt=.25f/((s.NoV*(1-k)+k)*(nls*(1-k)+k));V3 sp=schlick(s.F0,vh)*(Dg*Vt*nls);
    if(s.coat>0){float ca=.018f,cp=std::min(1.f,ca+sinA*.5f);float c2=cp*cp,ce=nh*nh*(c2-1)+1;float Dc=c2/(PI*ce*ce)*(ca/cp)*(ca/cp);float f=.05f+.95f*std::pow(1-vh,5.f);f*=s.coat;sp=sp*(1-f)+V3(Dc*.25f/std::max(.05f,vh*vh+.02f)*f*nls);D=D*(1-f);}
    float m=mx(sp);if(m>60)sp=sp*(60/m);S=E*sp;}
  return true;}
inline V3 octDir(float u,float v){u=u*2-1;v=v*2-1;V3 d(u,v,1-std::fabs(u)-std::fabs(v));if(d.z<0){float x=d.x;d.x=(1-std::fabs(d.y))*(x>=0?1:-1);d.y=(1-std::fabs(x))*(d.y>=0?1:-1);}return normalize(d);}
// shadow ray from a surface to a random point (uu,vv) on a light
template<class Lt> inline void lightRay(const Lt&l,const SP&s,float uu,float vv,V3&o,V3&d,float&tn,float&tf){float rr=std::sqrt(uu),ph=2*PI*vv;V3 b;if(l.type==L_SUN){V3 t=onb(-l.dir,b);d=normalize(-l.dir+(t*std::cos(ph)+b*std::sin(ph))*(rr*l.sinA));tf=1e6f;}
      else{V3 Lv=l.pos-s.P;float dd=length(Lv);V3 t=onb(Lv/std::max(dd,1e-6f),b);V3 e=Lv+(t*std::cos(ph)+b*std::sin(ph))*(rr*l.radius);float el=length(e);d=e/std::max(el,1e-6f);tf=std::max(el-l.radius*1.01f,el*.02f);}
      float gd=dot(d,s.Ng);tn=0;if(gd<=0){if(s.sss>0)tn=.10f*s.sss;else d=normalize(d+s.Ng*(-2*gd+1e-3f));}
      o=s.P+s.Ng*(gd<=0&&s.sss>0?0:s.eps);}
// first indirect ray of a path: picks the glossy or the diffuse lobe. c,u,v,hc random in 0..1; sf = specular weight, pd = 1/diffuse probability
inline void giStart(const SP&s,float u,float v,float c,float hc,V3&d,V3&sf,float&pd,bool&spec){V3 eb=envBRDF(s.F0,s.rough,s.NoV);float fc=s.coat*(.05f+.95f*std::pow(1-s.NoV,5.f));float ps=0;
        if(s.rough<.5f||s.coat>.05f){float ls=(s.rough<.5f?lum(eb):0)+fc,ld=lum(s.A);ps=clampf(ls/(ls+ld+1e-6f),.12f,.9f);if(ls<.012f)ps=0;}
        if(c<ps){spec=true;bool cl=s.coat>.05f&&(s.rough>=.5f||hc<fc/(fc+lum(eb)));float a=cl?.018f:s.rough*s.rough; // GGX VNDF (spherical caps)
          V3 b,t=onb(s.N,b);V3 Vl(dot(s.V,t),dot(s.V,b),dot(s.V,s.N));V3 vh=normalize(V3(Vl.x*a,Vl.y*a,Vl.z));float ph=2*PI*u,z=(1-v)*(1+vh.z)-vh.z,sn=std::sqrt(clampf(1-z*z,0,1));V3 cc=V3(sn*std::cos(ph),sn*std::sin(ph),z)+vh;V3 m=normalize(V3(cc.x*a,cc.y*a,std::max(1e-5f,cc.z)));
          V3 Hw=t*m.x+b*m.y+s.N*m.z;d=normalize(Hw*(2*dot(s.V,Hw))-s.V);if(s.rough<.5f&&s.coat>.05f)sf=eb+V3(fc);else sf=cl?V3(fc):eb;sf=sf*(1/ps);}
        else{spec=false;d=cosHemi(s.N,u,v);sf=ps>0?V3(0):eb;if(s.rough>=.5f)sf=eb*(1/(1-ps));}
        pd=1/(1-ps);float g=dot(d,s.Ng);if(g<=1e-3f)d=normalize(d+s.Ng*(2e-3f-2*g));}
// where a world position falls in a shadow map (kind: 1 ortho, 2 octahedral, 3 spot) and its distance along the map ray
template<class Mp> inline bool mapUV(const Mp&m,V3 P,float&u,float&v,float&dist){V3 d=P-m.pos;if(m.kind==1){u=dot(d,m.X)/m.ext*.5f+.5f;v=dot(d,m.Y)/m.ext*.5f+.5f;dist=dot(d,m.Z);}
  else if(m.kind==2){dist=length(d);float s=1/(std::fabs(d.x)+std::fabs(d.y)+std::fabs(d.z)+1e-9f);float a=d.x*s,b=d.y*s;if(d.z<0){float x=a;a=(1-std::fabs(b))*(x>=0?1:-1);b=(1-std::fabs(x))*(b>=0?1:-1);}u=a*.5f+.5f;v=b*.5f+.5f;}
  else{float z=dot(d,m.Z);if(z<1e-3f)return false;dist=length(d);u=dot(d,m.X)/(z*m.tanA)*.5f+.5f;v=dot(d,m.Y)/(z*m.tanA)*.5f+.5f;}
  return u>=0&&v>=0&&u<1&&v<1;}
// ---- sky. pix = angular pixel size
inline V3 skyRadiance(const Env&e,V3 D,float t,float pix,bool disc){float k=std::pow(clampf(1-D.y,0,1),3.f);V3 s=lerp(e.zenith,e.horizon,k);V3 M=normalize(e.moonDir);float cm=dot(D,M),ang=std::acos(clampf(cm,-1,1));float ml=lum(e.moonCol);
  if(ml>0){float r=ang/std::max(1e-4f,e.moonSize);if(disc){float edge=1-smooth(1-1.5f*pix/e.moonSize,1+1.5f*pix/e.moonSize,r);if(edge>0){V3 u=normalize(cross(V3(0,1,0),M)),v=cross(M,u);float x=dot(D,u)/e.moonSize,y=dot(D,v)/e.moonSize;float q=8;float cx=(std::floor(x*q)+.5f)/q,cy=(std::floor(y*q)+.5f)/q; // pixel-art maria, softly blended with fine relief
        float a=fbm3(V3(cx*1.6f+3.1f,cy*1.6f,2.3f),3,11),b=fbm3(V3(x*5,y*5,7.7f),3,12);float m=1-.55f*smooth(.45f,.68f,a)-.18f*(b-.3f);float limb=std::sqrt(std::max(0.f,1-r*r*.75f));s=lerp(s,e.moonCol*(m*(.65f+.35f*limb)),edge);}}
    float gl=std::exp(-r*.9f)*.05f+std::exp(-r*.22f)*.0075f;if(disc)gl*=smooth(.8f,1.15f,r);s+=e.moonCol*gl;}
  if(disc&&e.stars>0&&D.y>-.05f){ // cube-mapped jittered cells, gaussian profile never thinner than a pixel => no twinkle aliasing
    V3 a(std::fabs(D.x),std::fabs(D.y),std::fabs(D.z));int f=a.y>=a.x&&a.y>=a.z?1:(a.x>a.z?0:2);float m=a[f];float u=D[(f+1)%3]/m,v=D[(f+2)%3]/m;int face=f*2+(D[f]>0);const float G=46;float gu=(u+1)*G,gv=(v+1)*G;int iu=(int)std::floor(gu),iv=(int)std::floor(gv);float sig=std::max(pix*.75f,.0006f);
    for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){uint32_t h=hash3(iu+i,iv+j,face,991);if((h&255)>70)continue;float su=(iu+i+h01(hashu(h)))/G-1,sv=(iv+j+h01(hashu(h+1)))/G-1;float du=(u-su)*m,dv=(v-sv)*m;float d2=du*du+dv*dv;if(d2>sig*sig*16)continue;float mag=std::pow(h01(hashu(h+2)),6.f);float amp=.02f+mag*.9f;amp*=1+.25f*std::sin(t*(2+4*h01(hashu(h+3)))+h);float warm=h01(hashu(h+4));V3 c=lerp(V3(.7f,.82f,1),V3(1,.86f,.7f),warm*warm);s+=c*(e.stars*amp*std::exp(-d2/(2*sig*sig))*std::min(1.f,.0012f*.0012f/(sig*sig)*1.5f)*smooth(-.05f,.15f,D.y)*(ang<e.moonSize*1.1f&&ml>0?0.f:1.f));}}
  return s;}
}
