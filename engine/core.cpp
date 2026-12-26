// VOXFILM renderer - command line and frame pipeline.
//   render <shot>                                       list shots when the id is unknown
//   stills : t=1.5 w=360 spp=16 out=x.png               (single frame, brute-force samples + denoise)
//   frames : f0=0 f1=119 w=1080 dir=DIR | mp4=seg.mp4   (temporal pipeline; chunks are exact, no warm-up artefacts)
//   gpu    : gpu=auto (NVIDIA RTX card when there is one, else CPU) | 0 (CPU) | 1 (GPU or stop) | emu (GPU code on the CPU, for tests)
//   gpu-check : compiles the GPU program with this binary's materials and reports errors; needs no GPU
//   options: preset=preview|final  spp= aa= nee= bounces= r= r2= oidn=0|1|2 lod=0 (exact GI geometry) fog=0 dof=0 mblur=0 taa=0 denoise=0 ao=.5 clamp=4 temporal=1 (still through the film pipeline) v=2 (timings) crf=12
//   look   : style=cel|real (default: what the shot asks for in Scene::cel)  line= (ink width, 0 none) gi= (bounced light in cel, 0 = flattest and fastest) bands=
//              ex= (exposure multiplier) grain= camx= camy= camz= (camera offset, look-dev only) dbg=albedo|normal|light|fog|count|depth
#include "core.h"
#include "gpu.h"
#include <cstdio>
#include <cstdlib>
#include <map>
#include <deque>
#include <omp.h>
#ifndef _WIN32
#include <sys/resource.h>
static double peakRamGB(){rusage ru;getrusage(RUSAGE_SELF,&ru);return ru.ru_maxrss/1048576.;}
#endif
#include <unistd.h>
using namespace core;
int main(int c,char**v){std::string id=c>1?v[1]:"";std::map<std::string,std::string> a;for(int i=2;i<c;i++){std::string s=v[i];auto e=s.find('=');if(e==std::string::npos){printf("ignored argument %s (use key=value)\n",v[i]);continue;}a[s.substr(0,e)]=s.substr(e+1);}
  auto num=[&](const char*k,float d){return a.count(k)?(float)atof(a[k].c_str()):d;};auto str=[&](const char*k,const char*d){return a.count(k)?a[k]:std::string(d);};
  if(id=="gpu-check")return gpuCheck(gpuMaterials());
  Shot*sh=nullptr;for(auto&s:shots())if(s.id==id)sh=&s;if(!sh){puts("shots:");for(auto&s:shots())printf("  %s %.2fs (%d frames)\n",s.id.c_str(),s.dur,(int)std::lround(s.dur*FPS));return 1;}
  bool seq=a.count("f0")||a.count("f1")||a.count("mp4");std::string preset=str("preset",seq?"final":"still");Params P;
  if(preset=="final"){P.aa=8;P.spp=3;P.nee=2;P.bounces=3;P.R=5;P.R2=1;P.oidnQ=0;P.W=1080;}else if(preset=="preview"){P.aa=3;P.spp=2;P.nee=1;P.bounces=2;P.R=2;P.R2=1;P.oidnQ=0;P.W=360;}else{P.aa=12;P.spp=16;P.nee=2;P.bounces=3;P.oidnQ=2;P.W=360;}
  P.W=(int)num("w",P.W);P.W=std::max(16,P.W/2*2);P.H=(int)num("h",std::lround(P.W*16/9.f/2)*2);P.spp=std::max(1,(int)num("spp",P.spp));P.aa=std::max(1,(int)num("aa",preset=="still"?std::clamp(P.spp,4,12):P.aa));P.nee=num("nee",P.nee);P.bounces=num("bounces",P.bounces);P.R=num("r",P.R);P.R2=num("r2",P.R2);P.oidnQ=num("oidn",P.oidnQ);P.denoise=num("denoise",1);P.fog=num("fog",1);P.dof=num("dof",1);P.mblur=num("mblur",1);P.taa=num("taa",1);P.ao=num("ao",P.ao);P.giClamp=num("clamp",P.giClamp);P.rr=num("rr",P.rr);P.despike=num("despike",P.despike);P.fogM=num("fogm",P.fogM);P.dbg=str("dbg","");P.verbose=num("v",1);P.shutter=num("shutter",.5f);P.adapt=num("adapt",1);P.lod=num("lod",1);P.sortGI=num("sort",0);
  bool temporal=seq||num("temporal",preset=="final"||preset=="preview");if(!temporal)P.R=P.R2=0;if(!P.taa)P.R2=0;
  int nF=std::max(1,(int)std::lround(sh->dur*FPS));int f0=0,f1=0;float tStill=num("t",0);if(seq){f0=(int)num("f0",0);f1=(int)num("f1",a.count("f0")&&!a.count("mp4")?f0:nF-1);}else if(temporal){f0=f1=(int)std::lround(tStill*FPS);}
  if(f1<f0)f1=f0;int lastF=std::max(nF-1,f1);
  Scene S;auto tb=clk::now();sh->build(S);printf("%s: %dx%d %s aa=%d spp=%d nee=%d bounces=%d window=+-%d taa=+-%d, frames %d..%d of %d, build %.2fs, %d threads\n",id.c_str(),P.W,P.H,preset.c_str(),P.aa,P.spp,P.nee,P.bounces,P.R,P.R2,f0,f1,nF,since(tb),omp_get_max_threads());fflush(stdout);
  float ex=num("ex",1),grO=num("grain",-1);V3 cof(num("camx",0),num("camy",0),num("camz",0));if(sh->animate)sh->animate(S,0);
  if(a.count("style")?a["style"]=="cel":S.cel.on){if(!a.count("mblur"))P.mblur=false;if(S.cel.gi<=0||(a.count("gi")&&num("gi",0)<=0)){P.R=0;P.denoise=false;}if(!a.count("aa"))P.aa=std::max(P.aa,12);} // drawn frames are not blurred; without bounced light there is no noise to filter
  auto capture=[&](int f,float t,FrameState&s){for(auto&I:S.inst)I.prev=I.xf;if(sh->animate)sh->animate(S,t);s.f=f;s.t=t;size_t n=S.inst.size();s.xf.resize(n);s.vis.resize(n);s.tint.resize(n);for(size_t i=0;i<n;i++){s.xf[i]=S.inst[i].xf;s.vis[i]=S.inst[i].visible;s.tint[i]=S.inst[i].tint;}s.lights=S.lights;s.env=S.env;s.post=S.post;s.cel=S.cel;if(a.count("style"))s.cel.on=a["style"]=="cel";if(a.count("line"))s.cel.line=num("line",0);if(a.count("gi"))s.cel.gi=num("gi",0);if(a.count("bands"))s.cel.bands=(int)num("bands",3);s.post.exposure*=ex;if(grO>=0)s.post.grain=grO;Camera k=S.cam;k.pos+=cof;s.cam=makeCam(k,P.W,P.H);};
  auto timeOf=[&](int f){return temporal?f/(float)FPS:tStill;};
  std::unique_ptr<GpuRenderer> gpu;SceneRT R;R.lod=P.lod;const std::string gm=str("gpu","auto");
  auto setup=[&](bool useGpu){ // probe the whole shot once: which instances ever move, and what the camera sees
    std::vector<FrameState> pr;std::vector<uint8_t> dm(S.inst.size(),0);FrameState fs;for(int f=0;f<=lastF+(temporal?0:1);f++){capture(f,!temporal&&f==lastF+1?tStill:f/(float)FPS,fs);if(f==0){pr.push_back(fs);continue;}for(size_t i=0;i<dm.size();i++)dm[i]|=memcmp(&fs.xf[i],&pr[0].xf[i],sizeof(Xf))!=0||fs.vis[i]!=pr[0].vis[i];if(f%std::max(1,lastF/8)==0||f>=lastF)pr.push_back(fs);}
    if(useGpu){
      try{gpu.reset(new GpuRenderer(S,pr,dm,P,gm=="emu"));}catch(const GpuError&e){gpu.reset();if(gm!="auto"){printf("gpu: %s\n",e.what());return false;}printf("using the CPU (gpu: %s)\n",e.what());}
    }
    if(!gpu)R.init(S,pr,dm);
    return true;};
  if(!setup(gm!="0"))return 1;
  Denoiser dn;std::string dir=str("dir","."),mp4=str("mp4",""),outN=str("out",("out_"+id+".png").c_str());if(seq&&mp4.empty())makeDir(dir.c_str());
  FILE*pipe=nullptr;if(!mp4.empty()){std::string cmd="ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s "+std::to_string(P.W)+"x"+std::to_string(P.H)+" -r "+std::to_string(FPS)+" -i - -vf scale=out_color_matrix=bt709:out_range=tv -c:v libx264 -preset "+str("x264","fast")+" -crf "+str("crf","12")+" -pix_fmt yuv420p -colorspace bt709 -color_primaries bt709 -color_trc bt709 -movflags +faststart " VF_Q+mp4+VF_Q;pipe=popen(cmd.c_str(),VF_POPEN_W);if(!pipe){puts("cannot start ffmpeg");return 1;}}
  // rings
  std::map<int,std::unique_ptr<FrameBuf>> nb;std::vector<std::unique_ptr<FrameBuf>> freeB;std::map<int,std::unique_ptr<ImgF>> dc;std::vector<std::unique_ptr<ImgF>> freeI;double tT=0,tO=0,tG=0,tA=0,tP=0,tW=0;int nT=0;
  auto noisy=[&](int f)->FrameBuf&{auto&p=nb[f];if(!p){if(freeB.size()){p=std::move(freeB.back());freeB.pop_back();}else{p.reset(new FrameBuf);if(gpu){p->qw=(P.W+3)/4;p->qh=(P.H+3)/4;}else p->alloc(P.W,P.H);}auto t0=clk::now();p->f=f;capture(f,timeOf(f),p->st);p->cam=p->st.cam;p->spp=P.spp;
      if(P.R>0){int d=std::min(f,lastF-f);if(d<P.R)p->spp=(int)std::lround(P.spp*(1+.8f*(P.R-d)/P.R));} // the window is one-sided at the ends of a shot: compensate with samples
      if(gpu)gpu->render(*p,P);else{R.setFrame(p->st,P);renderFrame(R,*p,P);}tT+=since(t0);nT++;}return *p;};
  auto newI=[&]{std::unique_ptr<ImgF> p;if(freeI.size()){p=std::move(freeI.back());freeI.pop_back();}else p.reset(new ImgF);return p;};
  auto clean=[&](int f)->ImgF&{auto&p=dc[f];if(!p){p=newI();std::vector<FrameBuf*> win;for(int g=std::max(0,f-P.R);g<=std::min(lastF,f+P.R);g++)win.push_back(&noisy(temporal?g:f));FrameBuf&cur=noisy(f);auto t0=clk::now();if(gpu){gpu->clean(win,cur,*p,P);tG+=since(t0);p->f=f;return *p;}temporalGather(win,cur,*p,P);tG+=since(t0);t0=clk::now();if(P.denoise&&P.dbg.empty())dn.run(*p,cur,P,cur.st.post.exposure*1.2f);tO+=since(t0);if(P.dbg.empty())composite(cur,*p,P);p->f=f;}return *p;};
  // the finished linear picture of frame f; ta holds it when temporal antialiasing made a new image
  auto picture=[&](int f,std::unique_ptr<ImgF>&ta)->ImgF*{int lo=std::max(0,f-P.R2),hi=std::min(lastF,f+P.R2);if(!temporal)lo=hi=f;for(int g=lo;g<=hi;g++)clean(g);FrameBuf&cur=noisy(f);ImgF*src=dc[f].get();auto t0=clk::now();
    if(P.R2>0&&P.dbg.empty()){ta=newI();std::vector<std::pair<FrameBuf*,ImgF*>> w;for(int g=lo;g<=hi;g++)w.push_back({nb[g].get(),dc[g].get()});if(gpu)gpu->taa(w,cur,*src,*ta,P);else taaGather(w,cur,*src,*ta,P);src=ta.get();}if(gpu)gpu->fetch(cur,*src,P,!P.dbg.empty());tA+=since(t0);return src;};
  // The card failed in the middle of the shot: carry on with the CPU. The GPU renderer dropped the meshes, so the shot is built again; frames depend only on their number, so frame f can simply be made anew.
  auto toCpu=[&](std::unique_ptr<ImgF>&ta){ta.reset();dc.clear();nb.clear();freeI.clear();freeB.clear();gpu.reset();S=Scene();sh->build(S);if(sh->animate)sh->animate(S,0);setup(false);}; // images on the card go before the card does
  double T0=0;auto w0=clk::now();double c0=cpuTime();std::vector<uint8_t> rgb;
  for(int f=f0;f<=f1;f++){auto tf=clk::now();double cf=cpuTime();std::unique_ptr<ImgF> ta;ImgF*src=nullptr;
    try{src=picture(f,ta);}catch(const GpuError&e){
      if(gm=="1"){printf("gpu: %s (frame %d)\n",e.what(),f);if(pipe)pclose(pipe);fflush(stdout);_exit(1);}
      printf("the GPU failed at frame %d, going on with the CPU (gpu: %s)\n",f,e.what());fflush(stdout);toCpu(ta);src=picture(f,ta);}
    FrameBuf&cur=noisy(f);auto t0=clk::now();
    if(P.dbg.size()){size_t N=(size_t)P.W*P.H;rgb.resize(N*3);for(size_t g=0;g<N;g++)for(int k=0;k<3;k++){float q=0;if(P.dbg=="albedo")q=cur.A[g*3+k];else if(P.dbg=="normal")q=(float)cur.Nr[g*3+k]*.5f+.5f;else if(P.dbg=="fog")q=(float)cur.E[g*3+k]*cur.st.post.exposure;else if(P.dbg=="depth")q=1/(1+cur.z[g]*.2f);else if(P.dbg=="light")q=(float)cur.Ld[g*3+k]*cur.st.post.exposure*.5f;else if(P.dbg=="spec")q=(float)cur.Ls[g*3+k]*cur.st.post.exposure;else q=src->c[g*3+k];rgb[g*3+k]=(uint8_t)(clampf(std::pow(std::max(q,0.f),1/2.2f),0,1)*255);}}
    else{FrameState pv,nx;const FrameState*pp=nullptr,*np=nullptr;if(temporal&&P.mblur){if(nb.count(f-1)&&nb[f-1])pp=&nb[f-1]->st;else if(f>0){capture(f-1,timeOf(f-1),pv);pp=&pv;}if(nb.count(f+1)&&nb[f+1])np=&nb[f+1]->st;else if(f<lastF){capture(f+1,timeOf(f+1),nx);np=&nx;}}postChain(cur,pp,np,*src,rgb,P);}
    tP+=since(t0);t0=clk::now();std::string fn=outN;if(pipe){fn=mp4;if(fwrite(rgb.data(),1,rgb.size(),pipe)!=rgb.size()){puts("ffmpeg pipe failed");return 1;}}else{if(seq){char b[32];snprintf(b,32,"/%05d.png",f);fn=dir+b;if(a.count("out")&&f0==f1)fn=outN;}writeImage(fn,rgb.data(),P.W,P.H);}tW+=since(t0);
    if(ta)freeI.push_back(std::move(ta));
    for(auto it=dc.begin();it!=dc.end();)if(it->first<=f-P.R2){if(it->second)freeI.push_back(std::move(it->second));it=dc.erase(it);}else ++it;
    for(auto it=nb.begin();it!=nb.end();)if(it->first<=f-P.R-P.R2&&it->first<f){if(it->second)freeB.push_back(std::move(it->second));it=nb.erase(it);}else ++it;
    if(P.verbose)printf("frame %d t=%.3f %.2fs (cpu %.1fs) %s\n",f,cur.st.t,since(tf),cpuTime()-cf,pipe?"":fn.c_str());fflush(stdout);T0+=since(tf);}
  if(pipe)if(pclose(pipe)){puts("ffmpeg failed");return 1;}
  int n=f1-f0+1;printf("total %.1fs, %.2fs/frame wall, %.1f cpu-s/frame | per output frame: trace %.2f (%d noisy frames) temporal %.2f oidn %.2f taa %.2f post %.2f write %.2f | peak RAM %.2f GB\n",since(w0),since(w0)/n,(cpuTime()-c0)/n,tT/n,nT,tG/n,tO/n,tA/n,tP/n,tW/n,peakRamGB());if(gpu)puts(gpu->report().c_str());fflush(stdout);
  _exit(0);} // skip slow teardown
