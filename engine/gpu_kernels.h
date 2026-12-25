// Everything the graphics card computes, as plain functions of one pixel: shadow maps, fog, path tracing, temporal filter, TAA.
// Compiled twice: for the GPU by gpu_device.cpp (OptiX traces the rays) and for the CPU by gpu_emu.cpp (Embree does), which lets
// `gpu=emu` check the GPU code on machines without a GPU. Mirrors core_trace / core_scene / core_temporal; change them together.
// The includer provides LP (the launch parameters), traceHit and traceOccluded.
#pragma once
#include "gpu_types.h"
#include "gpu_trace.inl"
namespace core {
VF_FN void put3(h16*b,size_t g,V3 v){b[g*3]=toH(v.x);b[g*3+1]=toH(v.y);b[g*3+2]=toH(v.z);}
VF_FN V3 get3(const h16*b,size_t g){return V3(fromH(b[g*3]),fromH(b[g*3+1]),fromH(b[g*3+2]));}
VF_FN V3 get3(const float*b,size_t g){return V3(b[g*3],b[g*3+1],b[g*3+2]);}
VF_FN void put3(float*b,size_t g,V3 v){b[g*3]=v.x;b[g*3+1]=v.y;b[g*3+2]=v.z;}
VF_FN int clampi(int x,int a,int b){return x<a?a:x>b?b:x;}
// ------------------------------------------------------------------ shadow maps
VF_FN void kShadowMap(int x,int y){const GMap&m=LP.sm;int n=m.n;float u=(x+.5f)/n,w=(y+.5f)/n;V3 O=m.pos,D;
  if(m.kind==1){O=O+m.X*((u*2-1)*m.ext)+m.Y*((w*2-1)*m.ext);D=m.Z;}else if(m.kind==2)D=octDir(u,w);else D=normalize(m.Z+m.X*((u*2-1)*m.tanA)+m.Y*((w*2-1)*m.tanA));
  GHit h;m.d[(size_t)y*n+x]=traceHit(O,D,m.tn,1e6f,4,h,false)?h.t:1e6f;}
VF_FN float mapNearest(const GMap&m,V3 P,float bias){float u,v,z;if(!mapUV(m,P,u,v,z))return 1;return m.d[(size_t)(int)(v*m.n)*m.n+(int)(u*m.n)]>z-bias?1.f:0.f;}
VF_FN float mapLinear(const GMap&m,V3 P,float bias){float u,v,z;if(!mapUV(m,P,u,v,z))return 1;z-=bias;int n=m.n;float x=u*n-.5f,y=v*n-.5f;int ix=(int)std::floor(x),iy=(int)std::floor(y);float a=x-ix,b=y-iy;int x0=clampi(ix,0,n-1),x1=clampi(ix+1,0,n-1),y0=clampi(iy,0,n-1),y1=clampi(iy+1,0,n-1);
  const float*r0=m.d+(size_t)y0*n,*r1=m.d+(size_t)y1*n;return (r0[x0]>z?(1-a)*(1-b):0)+(r0[x1]>z?a*(1-b):0)+(r1[x0]>z?(1-a)*b:0)+(r1[x1]>z?a*b:0);}
// ------------------------------------------------------------------ fog: one column of the froxel grid, front to back
VF_FN float fogNoise(V3 q){int ix=(int)std::floor(q.x),iy=(int)std::floor(q.y),iz=(int)std::floor(q.z);float u=q.x-ix,v=q.y-iy,s=q.z-iz;ix&=63;
  auto R=[&](int y,int z){const uint8_t*p=LP.noise+((z&63)*64+(y&63))*68+ix;return lerp((float)p[0],(float)p[1],u);};
  return lerp(lerp(R(iy,iz),R(iy+1,iz),v),lerp(R(iy,iz+1),R(iy+1,iz+1),v),s)*(1/255.f);}
VF_FN void kFog(int x,int y){const Env&e=LP.env;const Cam&c=LP.cur.cam;const int nx=LP.fx,ny=LP.fy,nz=LP.fz,M=LP.fogM;V3 d=c.dir((x+.5f)/nx*LP.W,(y+.5f)/ny*LP.H);float dl=length(d);V3 w=d/dl;float g=e.fogAniso;
  float ig=std::fmod(52.9829189f*std::fmod(.06711056f*x+.00583715f*y,1.f),1.f);float sx=2*c.th*c.asp/nx,sy=-2*c.th/ny;V3 wind=e.wind*LP.t;V3 S(0);float T=1;
  for(int k=0;k<=nz;k++){float*o=LP.fogS+(((size_t)k*ny+y)*nx+x)*4;o[0]=S.x;o[1]=S.y;o[2]=S.z;o[3]=T;if(k==nz)break;
    float z0=k?LP.zn*std::exp(LP.ln*k/nz):0,z1=LP.zn*std::exp(LP.ln*(k+1)/nz),dz=z1-z0;V3 p=c.o+d*(z0+dz*.5f);
    float dens=std::exp(std::max(p.y-e.fogBase,0.f)*(-1/std::max(.05f,e.fogHeight)))*e.fog;if(e.fogNoise>0)dens*=std::max(.03f,1+std::exp(-dz*.6f)*e.fogNoise*2.2f*(fogNoise((p-wind)*V3(5,8,5))-.5f));
    V3 C=e.fogAmbient;
    for(int i=0;i<LP.nL;i++){const GLight&l=LP.L[i];if(l.range<=0)continue;float W;
      if(l.type==L_SUN){float q=1+g*g+2*g*dot(l.dir,w);W=(1-g*g)/(4*PI*q*std::sqrt(q))*l.volume;}
      else{V3 op=l.pos-c.o;float b=dot(op,w),h2=std::max(0.f,dot(op,op)-b*b),R2=l.range*l.range;if(h2>=R2)continue;float minh=std::max(l.radius,.6f*c.th*2/ny*std::max(b,.1f)),ih=1/std::max(std::sqrt(h2),minh);
        float t0=z0*dl-b,t1=z1*dl-b,tm=(t0+t1)*.5f,r2=tm*tm+h2;float ed=clampf((1-r2/R2)*1.6f,0,1);if(ed<=0)continue;float I=(std::atan(t1*ih)-std::atan(t0*ih))*ih/(t1-t0);float ct=-tm/std::sqrt(r2+minh*minh*.25f),q=1+g*g-2*g*ct;
        W=I*(1-g*g)/(4*PI*q*std::sqrt(q))*ed*l.volume*std::exp(-std::fabs(tm)*e.fog);}
      if(l.map>=0||l.type==L_SPOT){float vis=0;for(int m=0;m<M;m++){float j=(fr(k*.7548776662f+ig+l.idx*.31f)+m)/M,jx=fr((m+.5f)/M+k*.381966f)-.5f,jy=fr((m*2+.5f)/M+(m*2>=M?.25f/M:0)+k*.2360680f)-.5f;
          V3 q=c.o+(d+c.rt*(jx*sx)+c.up*(jy*sy))*(z0+dz*j);float v=l.map>=0?mapLinear(LP.maps[l.map],q,.06f):1;if(l.type==L_SPOT){V3 a=q-l.pos;v*=smooth(l.cosOut,l.cosIn,dot(a,l.dir)/std::sqrt(dot(a,a)+1e-9f));}vis+=v;}W*=vis/M;}
      C+=l.power*W;}
    float a=std::exp(-dens*dz*dl);S+=C*e.fogAlbedo*(T*(1-a));T*=a;}}
VF_FN void fogLookup(float u,float v,float z,V3&s,float&t){if(!LP.fogOn){s=V3(0);t=1;return;}const int nx=LP.fx,ny=LP.fy,nz=LP.fz;float k,z1=LP.zn*std::exp(LP.ln/nz);if(z<z1)k=z/z1;else k=std::log(z/LP.zn)/LP.ln*nz;k=clampf(k,0,nz-.0001f);int kz=(int)k;float fz=k-kz;
  float x=u*nx-.5f,y=v*ny-.5f;int ix=(int)std::floor(x+.5f),iy=(int)std::floor(y+.5f);float a=x-ix,b=y-iy;float wx[3]={.5f*(.5f-a)*(.5f-a),.75f-a*a,.5f*(.5f+a)*(.5f+a)},wy[3]={.5f*(.5f-b)*(.5f-b),.75f-b*b,.5f*(.5f+b)*(.5f+b)};
  s=V3(0);t=0;for(int j=0;j<3;j++){int yy=clampi(iy+j-1,0,ny-1);for(int i=0;i<3;i++){int xx=clampi(ix+i-1,0,nx-1);const float*p=LP.fogS+(((size_t)kz*ny+yy)*nx+xx)*4,*q=p+(size_t)ny*nx*4;float w=wx[i]*wy[j];s+=V3(lerp(p[0],q[0],fz),lerp(p[1],q[1],fz),lerp(p[2],q[2],fz))*w;t+=lerp(p[3],q[3],fz)*w;}}}
// ------------------------------------------------------------------ shading a hit
VF_FN void evalHit(const GHit&h,V3 D,float fp,SP&s){const GInst&I=LP.cur.inst[h.inst];const GMesh&m=LP.mesh[I.mesh];const uint32_t*id=m.I+(size_t)h.prim*3;uint32_t a=id[0],b=id[1],c=id[2];float u=h.u,v=h.v,w=1-u-v;V3 p0=m.P[a],p1=m.P[b],p2=m.P[c];
  ShadeIn in;in.P=p0*w+p1*u+p2*v;V3 ng=normalize(cross(p1-p0,p2-p0));in.N=m.N?normalize(m.N[a]*w+m.N[b]*u+m.N[c]*v):ng;in.col=m.C?m.C[a]*w+m.C[b]*u+m.C[c]*v:V3(1);in.cav=m.K?m.K[a]*w+m.K[b]*u+m.K[c]*v:1.f;
  in.wP=I.xf.p(in.P);in.seed=I.seed;in.tint=I.tint;in.t=LP.t;in.footprint=fp;uint32_t mi=m.M?m.M[h.prim]:0;if((int)mi>=LP.nMat)mi=0;const GMat&M=LP.mat[mi];int id2=M.id;
  shadePoint(M.m,[=](const Material&M,const ShadeIn&in,Surf&q){runMaterial(id2,M,in,q);},in,ng,I.inv,D,s);}
// ------------------------------------------------------------------ light sampling
VF_FN float lightWeight(const GLight&l,const SP&s,float lA,bool spec){V3 v;float sc=1,sA;if(l.type==L_SUN){v=-l.dir;sA=l.sinA;}
  else{v=l.pos-s.P;float d2=dot(v,v)+1e-9f,id=1/std::sqrt(d2);v=v*id;sc=1/std::max(d2,l.radius*l.radius);sA=std::min(l.radius*id,.95f);if(l.type==L_SPOT){float c=clampf((-dot(v,l.dir)-l.cosOut)/(l.cosIn-l.cosOut),0,1);sc*=c*c*(3-2*c);}if(sc<=0)return 0;}
  float nl=dot(v,s.N),gl=dot(v,s.Ng),e=nl+sA,nd=nl>sA?nl:e>0?e*e/(4*sA):0,r;
  if(s.sss>0){float w=.55f*s.sss,q=std::max((nl+w)/((1+w)*(1+w)),0.f);r=gl>-.45f?std::max(q,nd)*lA/PI:0;}else{if(gl+sA<=0)nd=0;r=nd*lA/PI;}
  if(spec&&nd>0){V3 h=v+s.V;float ih=1/std::sqrt(dot(h,h)+1e-9f);float nh=clampf(dot(h,s.N)*ih,0,1),vh=clampf(dot(h,s.V)*ih,0,1),f=1-vh,f2=f*f;f=f2*f2*f;auto lobe=[&](float a0){float ap=std::min(a0+sA*.7f,1.f),a2=ap*ap,dd=nh*nh*(a2-1)+1,k=a0/ap;return a2*k*k/(PI*dd*dd);};
    float lf=lum(s.F0),iv=.25f/std::max(.15f,s.NoV);float sp=lobe(s.rough*s.rough)*(lf+(1-lf)*f)*iv;if(s.coat>0)sp+=lobe(.018f)*(.05f+.95f*f)*s.coat*iv;r+=std::min(sp,60.f)*nd;}
  return r*l.lumP*sc;}
// chooses n lights by systematic resampling on the unshadowed contribution times a shadow-map prior, traces the shadow rays and adds up what arrives
VF_FN void directLight(const SP&s,int n,float xi,bool spec,float u0,float v0,V3&oD,V3&oS){oD=oS=V3(0);int nl=LP.nL;if(!nl)return;float w[64];float W=0,lA=lum(s.A)+1e-4f;for(int i=0;i<nl;i++){float q=lightWeight(LP.L[i],s,lA,spec);w[i]=q>0?q:0;W+=w[i];}
  if(!(W>1e-9f))return;float th=W*.02f;int cnt=0;for(int i=0;i<nl;i++)cnt+=w[i]>th;if(cnt>1){V3 pp=s.P+s.Ng*.05f;W=0;for(int i=0;i<nl;i++){if(w[i]>th&&LP.L[i].map>=0)w[i]*=.2f+.8f*mapNearest(LP.maps[LP.L[i].map],pp,.05f);W+=w[i];}}
  float step=W/n,at=xi*step,acc=0;int k=0;for(int i=0;i<nl&&k<n;i++){if(w[i]<=0)continue;acc+=w[i];if(at>=acc)continue;const GLight&l=LP.L[i];float g=step/w[i];V3 D,S;bool ok=lightC(l,s,D,S,spec);
    while(at<acc&&k<n){int kk=k++;at+=step;if(!ok)continue;V3 o,d;float tn,tf;lightRay(l,s,fr(u0+kk*.7548776662f),fr(v0+kk*.5698402910f),o,d,tn,tf);if(!traceOccluded(o,d,tn,tf)){oD+=D*g;oS+=S*g;}}}}
// ------------------------------------------------------------------ cel shading (cel.h): camera rays around a sample
VF_FN void celProbe(const V3*d,int n,CelHit*o){V3 c=LP.cur.cam.o;for(int i=0;i<n;i++){GHit h;if(!traceHit(c,d[i],.02f,1e6f,1,h,false)){o[i].t=-1;continue;}const GInst&I=LP.cur.inst[h.inst];const GMesh&m=LP.mesh[I.mesh];const uint32_t*id=m.I+(size_t)h.prim*3;V3 p0=m.P[id[0]],g=cross(m.P[id[1]]-p0,m.P[id[2]]-p0);
    V3 N=normalize(V3(dot(I.inv.X,g),dot(I.inv.Y,g),dot(I.inv.Z,g)));if(dot(N,d[i])>0)N=-N;o[i].t=h.t;o[i].P=c+d[i]*h.t;o[i].N=N;}}
// ------------------------------------------------------------------ one pixel: anti-aliased G-buffer, direct light, multi-bounce GI
VF_FN void kLight(int x,int y){const GFrame&F=LP.cur;const Cam&cam=F.cam;const Env&env=LP.env;int W=LP.W,H=LP.H,aa=LP.aa,spp=F.spp;float ft=LP.t,pix=2*cam.th/H,expo=LP.expo;size_t gi=(size_t)y*W+x;
  SP sp[GCHUNK];int cand[GCHUNK];for(int p=0;p<GCHUNK;p++)cand[p]=-1;V3 sA(0),sN(0),sE(0),a0(-1),e0(0),c0(0);float sT=0,sS=0,cov=0,cnt=0;bool same=true;float fz=1e5f;uint32_t fid=GNONE,fnr=packN(V3(0),1);uint32_t hp=hash3(x,y,0,51),h5=hash3(x,y,5);
  for(int s=0;s<aa;s++){if(s==(LP.cel.on?CELMIN:3)&&LP.adapt&&same)break;float ox=0,oy=0;if(s){float a=2*PI*((s-1+h01(hp))/(aa-1)),rr=.62f*std::sqrt((((s*5+(hp&7))%(aa-1))+.65f)/(aa-1.f))+.12f;ox=rr*std::cos(a);oy=rr*std::sin(a);}
    V3 d=cam.dir(x+.5f+ox,y+.5f+oy);GHit h;bool hit=traceHit(cam.o,d,.02f,1e6f,1,h,false);float z=hit?h.t:1e5f;V3 fs;float ftm;fogLookup((x+.5f)/W,(y+.5f)/H,z,fs,ftm);sE+=fs;cnt+=1;V3 D=normalize(d);
    if(!hit){V3 sk=skyRadiance(env,D,ft,pix,true)*ftm;sE+=sk;if(s==0)e0=sk;else if(mx(sk-e0)*expo>.004f||mx(e0-sk)*expo>.004f||cov>0)same=false;continue;}
    SP q;evalHit(h,D,LP.cel.on?std::max(z*pix,LP.cel.detail*.5f):z*pix,q);
    if(LP.cel.on){const Cel&c=LP.cel;celPaint(c,q);float k=inkAt(c,cam,q,z,x+.5f+ox,y+.5f+oy,h01(hash3(x,y,s,77)),celProbe);V3 r=lerp(k<1?celLight(c,q,LP.nL,expo,[](int i)->const GLight&{return LP.L[i];},[](V3 o,V3 d,float tn,float tf){return traceOccluded(o,d,tn,tf);}):V3(0),c.ink*(1/expo),k);
      q.A=q.A*(1-k);q.F0=q.F0*(1-k);q.coat*=1-k;sE+=r*ftm;if(s==0)c0=r;else if(mx(r-c0)*expo>.01f||mx(c0-r)*expo>.01f)same=false;}
    if(cov==0){fz=z;fid=h.inst;fnr=packN(q.N,q.rough);}
    V3 da=q.A-a0;if(s==0){a0=q.A;e0=q.emit;}else if(same&&(cov==0||fid!=h.inst||dot(unpackN(fnr),q.N)<.992f||std::max(mx(da),-std::min(da.x,std::min(da.y,da.z)))>.02f+.05f*mx(q.A)||mx(q.emit)>0||mx(e0)>0||std::fabs(z-fz)>.01f*z))same=false;
    cov+=1;sA+=q.A;sS+=lum(envBRDF(q.F0,q.rough,q.NoV))+q.coat*.04f;sN+=q.N;sE+=q.emit*ftm;sT+=ftm;
    for(int p=0;p<LP.pn;p++){int want=(int)((h5+(uint32_t)(F.f*spp+LP.p0+p)*(aa>4?3u:1u))%aa);int score=(s-want+aa)%aa;if(cand[p]<0||score<cand[p]){cand[p]=score;sp[p]=q;}}}
  float ia=1/std::max(1.f,cnt),nl=length(sN);if(LP.p0==0){V3 E=sE*ia;F.z[gi]=fz;F.id[gi]=fid;F.nr[gi]=fnr;put3(F.A,gi,sA*ia);put3(F.Nr,gi,sN*ia);put3(F.E,gi,V3(std::min(E.x,60000.f),std::min(E.y,60000.f),std::min(E.z,60000.f)));F.T[gi]=toH(cov>0?sT/cov:1.f);F.Sa[gi]=toH(sS*ia);}
  float var=cov>1?clampf(1-nl/cov,0,1):0; // specular AA: widen the lobe by the normal spread inside the pixel
  V3 Ld(0),Ls(0);
  for(int p=0;p<LP.pn;p++){if(cand[p]<0)continue;SP&s0=sp[p];if(var>1e-4f){float a=s0.rough*s0.rough;a=std::sqrt(std::min(1.f,a*a+std::min(var*1.2f,.25f)));s0.rough=std::sqrt(a);}uint32_t fi=(uint32_t)F.f*spp+LP.p0+p;
    if(!LP.cel.on){uint32_t h=hash3(x,y,17),h2=hashu(h),h3=hashu(h2);V3 D,S;directLight(s0,LP.nee,fr(h01(h)+fi*.6180339887f),true,fr(h01(h2)+fi*.8191725134f),fr(h01(h3)+fi*.6710436067f),D,S);Ld+=D;Ls+=S;}
    if(LP.bounces<1||(LP.cel.on&&LP.cel.gi<=0))continue;uint32_t h=hash3(x,y,29),h2=hashu(h),h3=hashu(h2),h4=hashu(h3);V3 d,sf,o=s0.P+s0.Ng*s0.eps;float pd;bool spec;giStart(s0,fr(h01(h)+fi*.7548776662f),fr(h01(h2)+fi*.5698402910f),fr(h01(h3)+fi*.4142135623f),h01(h4+fi*0x9e3779b9u),d,sf,pd,spec);
    V3 thr(1),R(0);float ao=1,fp=0;
    for(int b=0;b<LP.bounces;b++){GHit g;if(!traceHit(o,d,0,1e6f,2,g,true)){R+=thr*skyRadiance(env,d,ft,.05f,false);break;}
      if(b==0&&!spec)ao=lerp(1.f,smooth(-.02f,.32f,g.t),LP.ao);fp+=g.t*(spec?.04f:.18f);SP s;evalHit(g,d,fp,s);
      if(mx(s.emit)>0){bool near=false;for(int i=0;i<LP.nL&&!near;i++){const GLight&l=LP.L[i];if(l.type!=L_SUN){V3 e=l.pos-s.P;float rr=l.radius+.45f;near=dot(e,e)<rr*rr;}}if(!near)R+=thr*s.emit;else if(spec&&b==0)R+=thr*s.emit*.25f;} // lights already sampled directly
      s.rough=std::max(s.rough,.5f);s.coat=0;Rng r{hash3(x,y,(int)(fi*8+b),1234)};float r0=r(),r1=r(),r2=r();V3 D,S;directLight(s,1,r0,false,r1,r2,D,S);R+=thr*D*(s.A+s.F0);
      if(b+1>=LP.bounces)break;thr=thr*(s.A+s.F0*.6f);float pc=std::min(1.f,mx(thr)*LP.rr+.05f);if(r()>=pc)break;thr=thr/pc;o=s.P+s.Ng*s.eps;float v=r(),u=r();d=cosHemi(s.N,u,v);float c=dot(d,s.Ng);if(c<=1e-3f)d=normalize(d+s.Ng*(2e-3f-2*c));}
    float cm=LP.giClamp/std::max(1e-6f,expo);V3 r=R*ao;float l=mx(r);if(!(l>=0))continue;if(l>cm)r=r*(cm/l);if(spec)Ls+=r*sf;else{Ld+=r*pd;Ls+=r*sf;}}
  Ls=Ls*(cov*ia);if(LP.cel.on){Ld=Ld*LP.cel.gi;Ls=Ls*LP.cel.gi;}if(LP.p0==0){LP.accD[gi]=Ld;LP.accS[gi]=Ls;}else{LP.accD[gi]+=Ld;LP.accS[gi]+=Ls;}}
// average the samples; an isolated sample may not outshine all its neighbours
VF_FN void kFinish(int x,int y){int W=LP.W,H=LP.H;size_t g=(size_t)y*W+x;float is=1.f/LP.cur.spp;for(int c=0;c<2;c++){const V3*B=c?LP.accS:LP.accD;V3 v=B[g]*is;
    if(LP.despike>0&&LP.cur.spp<=12&&x>0&&y>0&&x<W-1&&y<H-1){float m=0;for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)if(i|j)m=std::max(m,mx(B[g+(long long)j*W+i])*is);float l=mx(v),lim=(c?2.f:1.15f)*LP.despike;if(l>m*lim&&l>0)v=v*(m*lim/l);}
    put3(c?LP.cur.Ls:LP.cur.Ld,g,V3(std::min(v.x,60000.f),std::min(v.y,60000.f),std::min(v.z,60000.f)));}}
// quarter-res luminance statistics of the lighting
VF_FN void kStat1(int x,int y){const GFrame&F=LP.cur;int W=LP.W,H=LP.H;float m=0,m2=0;int n=0;for(int j=0;j<4;j++)for(int i=0;i<4;i++){int X=x*4+i,Y=y*4+j;if(X>=W||Y>=H)continue;size_t g=(size_t)Y*W+X;if(F.id[g]==GNONE)continue;V3 d=get3(F.Ld,g);float l=.3f*d.x+.5f*d.y+.2f*d.z+fromH(F.Ls[g*3+1])*2;l=std::sqrt(l);m+=l;m2+=l*l;n++;}
  float a=n?m/n:0,v=n>1?std::max(0.f,m2/n-a*a)/n:a*a;size_t o=((size_t)y*LP.qw+x)*2;LP.tmp[o]=a;LP.tmp[o+1]=v;}
VF_FN void kStat2(int x,int y){int qw=LP.qw,qh=LP.qh;float m=0,v=0,w=0;for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){int X=clampi(x+i,0,qw-1),Y=clampi(y+j,0,qh-1);float k=(i?1.f:2.f)*(j?1.f:2.f);size_t g=((size_t)Y*qw+X)*2;m+=k*LP.tmp[g];v+=k*k*LP.tmp[g+1];w+=k;}size_t o=((size_t)y*qw+x)*2;LP.cur.q[o]=m/w;LP.cur.q[o+1]=v/(w*w);}
// ------------------------------------------------------------------ two-sided temporal filter (see core_temporal.cpp)
VF_FN bool sameXf(const Xf&a,const Xf&b){auto e=[](V3 p,V3 q){return p.x==q.x&&p.y==q.y&&p.z==q.z;};return e(a.T,b.T)&&e(a.X,b.X)&&e(a.Y,b.Y)&&e(a.Z,b.Z);}
VF_FN void statAt(const float*p,float X,float Y,float&m,float&v){int qw=LP.qw,qh=LP.qh;X=clampf(X*.25f-.5f,0,qw-1.001f);Y=clampf(Y*.25f-.5f,0,qh-1.001f);int a=(int)X,b=(int)Y;float u=X-a,t=Y-b;int a1=clampi(a+1,0,qw-1),b1=clampi(b+1,0,qh-1);const float*q0=p+((size_t)b*qw+a)*2,*q1=p+((size_t)b*qw+a1)*2,*q2=p+((size_t)b1*qw+a)*2,*q3=p+((size_t)b1*qw+a1)*2;
  m=lerp(lerp(q0[0],q1[0],u),lerp(q2[0],q3[0],u),t);v=lerp(lerp(q0[1],q1[1],u),lerp(q2[1],q3[1],u),t);}
VF_FN void kGather(int x,int y){const GFrame&C=LP.cur;int W=LP.W,H=LP.H;size_t g=(size_t)y*W+x;V3 D=get3(C.Ld,g),S=get3(C.Ls,g),A=get3(C.A,g);uint32_t id=C.id[g];if(id==GNONE){put3(LP.img,g,A*D+S);return;}
  float w=C.spp,ws=w;D=D*w;S=S*w;const Cam&c=C.cam;V3 Pw=c.o+c.dir(x+.5f,y+.5f)*C.z[g];uint32_t pn=C.nr[g];V3 n=unpackN(pn);float ro=(pn>>24)/255.f;V3 vd=normalize(c.o-Pw);float m0,v0;statAt(C.q,x+.5f,y+.5f,m0,v0);const GInst&I=C.inst[id];
  for(int r=0;r<LP.nWin;r++){const GFrame&f=LP.win[r];V3 Pg=Pw,ng=n,vf=vd;if(I.dyn){const GInst&J=f.inst[id];if(!sameXf(I.xf,J.xf)){if(!J.vis)continue;Xf M=J.xf*I.inv;Pg=M.p(Pw);ng=normalize(M.v(n));vf=normalize(M.v(vd));}}
    float sx,sy,sz;if(!f.cam.proj(Pg,sx,sy,sz))continue;sx-=.5f;sy-=.5f;if(sx<-.5f||sy<-.5f||sx>W-.5f||sy>H-.5f)continue;int ix=(int)std::floor(sx),iy=(int)std::floor(sy);float a=sx-ix,b=sy-iy;
    float m1,v1;statAt(f.q,sx+.5f,sy+.5f,m1,v1);float dm=m1-m0,sv=v0+v1,rel=.0016f*(m0+m1)*(m0+m1),e=(dm*dm-sv)/(1.2f*sv+rel+1e-9f),wl=e>0?std::exp(-e*1.2f):1;if(wl<.01f)continue; // lighting changed there
    float wt=f.w*wl;V3 dv=vf-normalize(f.cam.o-Pg);float hw=.8f*ro*ro+.006f,kS=std::exp(-.25f*dot(dv,dv)/(hw*hw));
    float kk[4];size_t qq[4];int nq=0;float tot=0;for(int j=0;j<2;j++){int Y=iy+j;if(Y<0||Y>=H)continue;for(int i=0;i<2;i++){int X=ix+i;if(X<0||X>=W)continue;size_t q=(size_t)Y*W+X;if(f.id[q]!=id)continue;if(std::fabs(f.z[q]-sz)>.04f*sz+.02f)continue;float k=(i?a:1-a)*(j?b:1-b);if(k<.02f)continue;k*=clampf((dot(unpackN(f.nr[q]),ng)-.80f)*(1/.17f),0,1);if(k<=0)continue;kk[nq]=k;qq[nq++]=q;tot+=k;}}
    if(!nq)continue;float u=h01(hash3(x,y,f.f*31+C.f,71))*tot;int i=0;while(i<nq-1&&u>=kk[i]){u-=kk[i];i++;}float wd=std::min(1.f,tot*1.5f);if(wd<=.01f)continue;float k=wt*wd;D+=get3(f.Ld,qq[i])*k;S+=get3(f.Ls,qq[i])*(k*kS);w+=k;ws+=k*kS;}
  put3(LP.img,g,A*(D/w)+S/ws);}
// guide images for the denoiser
VF_FN void kAux(int x,int y){size_t g=(size_t)y*LP.W+x;V3 A=get3(LP.cur.A,g);float s=fromH(LP.cur.Sa[g]);put3(LP.aux,g,V3(std::min(1.f,A.x+s),std::min(1.f,A.y+s),std::min(1.f,A.z+s)));put3(LP.nrm,g,get3(LP.cur.Nr,g));V3 c=get3(LP.img,g);for(int k=0;k<3;k++)if(!(c[k]>=0))LP.img[g*3+k]=0;}
VF_FN void kComposite(int x,int y){size_t g=(size_t)y*LP.W+x;V3 c=get3(LP.img,g);put3(LP.img,g,V3(std::max(0.f,c.x),std::max(0.f,c.y),std::max(0.f,c.z))*fromH(LP.cur.T[g])+get3(LP.cur.E,g));}
// ------------------------------------------------------------------ final colour TAA
VF_FN V3 toY(V3 c){return V3(.25f*c.x+.5f*c.y+.25f*c.z,.5f*c.x-.5f*c.z,-.25f*c.x+.5f*c.y-.25f*c.z);}
VF_FN V3 fromY(V3 c){float t=c.x-c.z;return V3(t+c.y,c.x+c.z,t-c.y);}
VF_FN V3 taaAt(const float*im,int x,int y){V3 c=get3(im,(size_t)clampi(y,0,LP.H-1)*LP.W+clampi(x,0,LP.W-1))*LP.expo;return toY(c*(1/(1+mx(c))));}
VF_FN void kTaa(int x,int y){const GFrame&C=LP.cur;int W=LP.W,H=LP.H;size_t g=(size_t)y*W+x;V3 c0=taaAt(LP.img,x,y),m(0),m2(0),lo(1e9f),hi(-1e9f);float zb=C.z[g];uint32_t id=C.id[g];
  for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){V3 c=(i|j)?taaAt(LP.img,x+i,y+j):c0;m+=c;m2+=c*c;for(int k=0;k<3;k++){lo[k]=std::min(lo[k],c[k]);hi[k]=std::max(hi[k],c[k]);}size_t q=(size_t)clampi(y+j,0,H-1)*W+clampi(x+i,0,W-1);if(C.z[q]<zb*.98f){zb=C.z[q];id=C.id[q];}}
  m=m/9;for(int k=0;k<3;k++){float sd=std::sqrt(std::max(0.f,m2[k]/9-m[k]*m[k])),a=m[k]-1.25f*sd,b=m[k]+1.25f*sd;lo[k]=std::max(lo[k],std::min(a,c0[k]));hi[k]=std::min(hi[k],std::max(b,c0[k]));}
  V3 Pw=C.cam.o+C.cam.dir(x+.5f,y+.5f)*zb,acc=c0;float w=1;
  for(int r=0;r<LP.nWin;r++){const GFrame&f=LP.win[r];V3 Pg=Pw;if(id!=GNONE){const GInst&I=C.inst[id];if(I.dyn){const GInst&J=f.inst[id];if(!sameXf(I.xf,J.xf))Pg=J.xf.p(I.inv.p(Pw));}}
    float sx,sy,sz;if(!f.cam.proj(Pg,sx,sy,sz)||sx<0||sy<0||sx>=W||sy>=H)continue;sx-=.5f;sy-=.5f;int ix=(int)std::floor(sx),iy=(int)std::floor(sy);float a=sx-ix,b=sy-iy;V3 h(0);
    if(a<.01f&&b<.01f)h=taaAt(f.img,ix,iy);else{auto cr=[](float t,float*o){float t2=t*t,t3=t2*t;o[0]=-.5f*t+t2-.5f*t3;o[1]=1-2.5f*t2+1.5f*t3;o[2]=.5f*t+2*t2-1.5f*t3;o[3]=-.5f*t2+.5f*t3;};float wx[4],wy[4];cr(a,wx);cr(b,wy);for(int j=0;j<4;j++){V3 q(0);for(int i=0;i<4;i++)q+=taaAt(f.img,ix+i-1,iy+j-1)*wx[i];h+=q*wy[j];}}
    V3 hc;float dist=0;for(int k=0;k<3;k++){hc[k]=clampf(h[k],lo[k],hi[k]);dist+=std::fabs(hc[k]-h[k]);}float k=f.w*std::exp(-dist*18);acc+=hc*k;w+=k;}
  V3 c=fromY(acc/w);c=V3(std::max(c.x,0.f),std::max(c.y,0.f),std::max(c.z,0.f));float mm=std::min(.9999f,mx(c));put3(LP.out,g,c*(1/((1-mm)*LP.expo)));}
}
