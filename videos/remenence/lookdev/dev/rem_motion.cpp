// REMENENCE motion helpers: idle / walk / run cycles, blinks, pose blending (PersonPose conventions, anime rig proportions).
#include "rem_int.h"
namespace rem {
static float n1(float t,float k){return noise3(V3(t,k*7.13f,.37f),101)*2-1;}
float blinkLid(float t,uint32_t sd,float open){float lid=open;float per=3.3f;int k0=(int)std::floor(t/per);
  for(int k=k0-1;k<=k0+1;k++){float tk=k*per+per*(.15f+.7f*rnd(sd,k+500));float d=(t-tk)/.075f;if(std::fabs(d)<1){float c=1-d*d;lid=std::max(lid,lerp(open,1.f,c*c*(d<0?1.f:.95f)));}
    if(rnd(sd,k+900)<.25f){float d2=(t-tk-.32f)/.07f;if(std::fabs(d2)<1){float c=1-d2*d2;lid=std::max(lid,lerp(open,1.f,c*c));}}} // occasional double blink
  return lid;}
static float sacc(float t,uint32_t sd,int ax){float per=1.3f;int k=(int)std::floor(t/per+rnd(sd,ax*31)*per);float f=t/per+rnd(sd,ax*31)*per-k;float a=rnds(sd,k*3+ax),b=rnds(sd,(k-1)*3+ax);return lerp(b,a,smooth(0,.06f,f*per))*(ax?.12f:.22f);}
PersonPose idlePose(float t,uint32_t sd,float en){PersonPose p;float ph=rnd(sd,1)*6.28f;float ws=std::sin(t*.55f+ph)*.5f+.5f; // weight shift L<->R, ~11 s cycle
  float w=lerp(-1.f,1.f,smooth(.2f,.8f,ws));p.root=translate(V3(.018f*w,-.006f*std::fabs(w),0))*rotZ(-.022f*w)*rotY(.03f*n1(t*.15f,sd));
  p.legL=V3(.02f,0,.05f+.03f*w);p.legR=V3(-.02f,0,.05f-.03f*w);p.kneeL=.05f+.10f*smooth(0,1,-w);p.kneeR=.05f+.10f*smooth(0,1,w);p.footRotL=V3(-.03f,.12f,0);p.footRotR=V3(-.03f,.12f,0);
  p.spine=V3(.04f+.02f*n1(t*.2f,sd+1),.04f*n1(t*.12f,sd+2),.020f*w);p.neck=V3(.05f+.04f*n1(t*.25f,sd+3)*en,.10f*n1(t*.18f,sd+4)*en,-.02f*w+.03f*n1(t*.21f,sd+5));
  float br=t*1.55f+ph;p.breath=.5f+.5f*std::sin(br);p.spine.x+=.012f*std::sin(br);
  p.armL=V3(.04f+.03f*std::sin(br+.4f),.0f,.10f+.02f*std::sin(br));p.armR=V3(.04f+.03f*std::sin(br+.6f),.0f,.10f+.02f*std::sin(br+.3f));p.elbowL=.22f+.05f*n1(t*.3f,sd+6);p.elbowR=.22f+.05f*n1(t*.3f,sd+7);
  p.wristL=p.wristR=V3(.12f,.05f,0);p.fingersL=.25f;p.fingersR=.25f;float lid=blinkLid(t,sd,.12f);p.lidL=p.lidR=lid;p.gazeX=sacc(t,sd,0);p.gazeY=sacc(t,sd,1);return p;}
float walkStride(float sp){return 1.30f*clampf(sp,.3f,1.6f);}
float runStride(float ef){return 2.6f*clampf(ef,.3f,1.5f);}
PersonPose walkPose(float phase,float sp,float t,uint32_t sd){PersonPose p;float th=2*PI*phase;sp=clampf(sp,.3f,1.6f);float A=.36f*sp,s=std::sin(th),c=std::cos(th);
  // legs: hip flex/extend, knee flexes in swing (peak just after toe-off), small loading flex in stance
  auto knee=[&](float x){float sw=std::max(0.f,std::cos(x+.55f));float ld=std::max(0.f,std::sin(x-PI*.55f))*.12f;return .06f+(.62f*sp)*std::pow(sw,1.6f)+ld;};
  p.legL=V3(A*s,0,.03f);p.legR=V3(-A*s,0,.03f);p.kneeL=knee(th);p.kneeR=knee(th+PI);
  p.footRotL=V3(.30f*std::max(0.f,-std::sin(th-.5f))*sp-.10f*std::max(0.f,s),.10f,0);p.footRotR=V3(.30f*std::max(0.f,std::sin(th-.5f))*sp-.10f*std::max(0.f,-s),.10f,0);
  float drop=.79f*(1-std::cos(A*s))+.012f*(p.kneeL<p.kneeR?p.kneeL:p.kneeR); // keep the planted foot on the ground
  p.root=translate(V3(.012f*s*sp,-drop,0))*rotY(.07f*s*sp)*rotZ(.018f*std::sin(th+PI*.5f)*sp);
  p.spine=V3(.05f+.03f*sp,-.13f*s*sp,0);p.neck=V3(.02f,.06f*s*sp,0); // shoulders counter-rotate, head stays on target
  float aA=.30f*sp;p.armL=V3(-aA*s+.02f,0,.10f);p.armR=V3(aA*s+.02f,0,.10f);p.elbowL=.22f+.25f*std::max(0.f,-s)*sp;p.elbowR=.22f+.25f*std::max(0.f,s)*sp; // arms lag a touch (follow-through)
  p.wristL=p.wristR=V3(.12f,.05f,0);p.fingersL=p.fingersR=.3f;p.breath=.5f+.5f*std::sin(t*1.9f);p.lidL=p.lidR=blinkLid(t,sd,.12f);p.gazeX=sacc(t,sd,0)*.5f;return p;}
PersonPose runPose(float phase,float ef,float t,uint32_t sd){PersonPose p;float th=2*PI*phase;ef=clampf(ef,.3f,1.5f);float s=std::sin(th);float A=.72f*ef;
  auto knee=[&](float x){float sw=std::max(0.f,std::cos(x+.35f));return .30f+1.45f*ef*std::pow(sw,1.3f)+.15f*std::max(0.f,std::sin(x-PI*.5f));};
  p.legL=V3(A*s+.15f*ef,0,.04f);p.legR=V3(-A*s+.15f*ef,0,.04f);p.kneeL=knee(th);p.kneeR=knee(th+PI);
  p.footRotL=V3(.45f*std::max(0.f,-std::sin(th-.4f)),.08f,0);p.footRotR=V3(.45f*std::max(0.f,std::sin(th-.4f)),.08f,0);
  float bob=.035f*std::cos(2*th)*ef;p.root=translate(V3(0,-.07f*ef+bob,0))*rotY(.09f*s*ef)*rotZ(.03f*std::sin(th+PI*.5f));
  p.spine=V3(.30f*ef,-.20f*s*ef,0);p.neck=V3(-.20f*ef,.12f*s*ef,0);
  float aA=.55f*ef;p.armL=V3(-aA*s-.12f,-.25f*std::max(0.f,-s),.08f+.08f*std::max(0.f,s));p.armR=V3(aA*s-.12f,-.25f*std::max(0.f,s),.08f+.08f*std::max(0.f,-s));p.elbowL=1.15f+.95f*std::max(0.f,-s);p.elbowR=1.15f+.95f*std::max(0.f,s);p.wristL=p.wristR=V3(.2f,0,0);p.fingersL=p.fingersR=.9f;
  p.breath=.5f+.5f*std::sin(t*5.5f);p.mouth=.25f+.15f*std::sin(t*5.5f);p.brow=.35f;p.lidL=p.lidR=blinkLid(t,sd,.10f);return p;}
static Xf lerpXf(const Xf&a,const Xf&b,float k){Xf r;r.T=lerp(a.T,b.T,k);V3 Y=lerp(a.Y,b.Y,k),Z=lerp(a.Z,b.Z,k);float sy=lerp(length(a.Y),length(b.Y),k);Xf f=frameYZ(Y,Z,r.T);r.X=f.X*sy;r.Y=f.Y*sy;r.Z=f.Z*sy;return r;}
PersonPose lerpPose(const PersonPose&a,const PersonPose&b,float k){PersonPose p;auto L=[&](V3 x,V3 y){return lerp(x,y,k);};auto F=[&](float x,float y){return lerp(x,y,k);};
  p.root=lerpXf(a.root,b.root,k);p.spine=L(a.spine,b.spine);p.neck=L(a.neck,b.neck);p.armL=L(a.armL,b.armL);p.armR=L(a.armR,b.armR);p.elbowL=F(a.elbowL,b.elbowL);p.elbowR=F(a.elbowR,b.elbowR);
  p.legL=L(a.legL,b.legL);p.legR=L(a.legR,b.legR);p.kneeL=F(a.kneeL,b.kneeL);p.kneeR=F(a.kneeR,b.kneeR);p.lidL=F(a.lidL,b.lidL);p.lidR=F(a.lidR,b.lidR);p.gazeX=F(a.gazeX,b.gazeX);p.gazeY=F(a.gazeY,b.gazeY);
  p.brow=F(a.brow,b.brow);p.mouth=F(a.mouth,b.mouth);p.breath=F(a.breath,b.breath);p.shiver=F(a.shiver,b.shiver);p.wristL=L(a.wristL,b.wristL);p.wristR=L(a.wristR,b.wristR);
  p.fingersL=F(a.fingersL,b.fingersL);p.fingersR=F(a.fingersR,b.fingersR);p.footRotL=L(a.footRotL,b.footRotL);p.footRotR=L(a.footRotR,b.footRotR);p.eyeShine=F(a.eyeShine,b.eyeShine);return p;}
}
