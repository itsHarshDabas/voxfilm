#include "chars_cracks.h"
namespace vf{ namespace ck{
struct Seg{V3 a,b;float wa,wb;}; static constexpr float R=26;
static V3 fold(float u,float v){V3 p(u,v,R);if(u>R){p.z=R-(u-R);p.x=R;}else if(u<-R){p.z=R-(-R-u);p.x=-R;}else if(v>R){p.z=R-(v-R);p.y=R;}return p;} // unfold cube front/sides/top
static void walk(std::vector<Seg>&S,float u,float v,float ang,float len,float w,uint32_t s,int depth){ float L=0;int i=0;float a=ang;while(L<len){float st=1.4f+2.6f*hsh(i,s,1);float na=a+hs(i,s,2)*.95f;float nu=u+std::cos(na)*st,nv=v+std::sin(na)*st;float w0=w*(1-L/len*.8f),w1=w*(1-std::min(1.f,(L+st)/len)*.8f);S.push_back({fold(u,v),fold(nu,nv),w0,w1});u=nu;v=nv;L+=st;a=lerp(na,ang,.55f);
    if(depth>0&&hsh(i,s,3)<.36f)walk(S,u,v,a+(hsh(i,s,4)<.5f?1:-1)*(.5f+.7f*hsh(i,s,5)),(len-L)*(.35f+.4f*hsh(i,s,6)),w0*.62f,s*31+i*7+1,depth-1);i++;} }
static const std::vector<Seg>& segs(){ static std::vector<Seg> S=[]{std::vector<Seg> s;
  // impact at its left temple, radiating
  const float cu=14,cv=17; float an[6]={-2.35f,-1.2f,.35f,1.35f,2.6f,3.5f},ln[6]={24,20,30,24,20,15};for(int i=0;i<6;i++)walk(s,cu,cv,an[i],ln[i],.34f,101+i*17,2);
  walk(s,-12,8,2.0f,20,.22f,307,1); walk(s,3,-26,1.4f,9,.26f,401,1); walk(s,-18,-26,2.0f,13,.2f,449,1); return s;}(); return S; }
float crackDist(V3 p){float d=1e9f;for(auto&s:segs()){if(s.wa<.17f)continue;V3 e=s.b-s.a;float t=clampf(dot(p-s.a,e)/std::max(1e-6f,dot(e,e)),0,1);d=std::min(d,length(p-(s.a+e*t)));}return d;}
void crackField(V3 p,float fp,float&w,V3&g){ w=0;g=V3(0); float best=1e9f;V3 bd(0);float bw=0; for(auto&s:segs()){V3 e=s.b-s.a;float t=clampf(dot(p-s.a,e)/std::max(1e-6f,dot(e,e)),0,1);V3 d=p-(s.a+e*t);float wd=lerp(s.wa,s.wb,t);float l=length(d)-wd;if(l<best){best=l;bd=d;bw=wd;}}
  float soft=std::max(.05f,fp*.8f); w=smooth(soft,-soft*.5f,best)*clampf(bw*2/std::max(fp,.01f),0,1); if(best<.35f&&fp<.5f)g=normalize(bd+V3(1e-5f))*(smooth(.35f,.0f,best)*(1-w)*-.8f); }
}}
