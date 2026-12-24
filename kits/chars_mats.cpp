#include "meshkit_chars.h"
#include "chars_mats.h"
namespace vf{ namespace ck{
std::vector<int> addCharMats(Scene&S){ MatFn fs[MT_COUNT]={fSkin,fCloth,fHair,fSclera,fIris,fWet,fPorc,fTeeth,fFlesh,fLeather,fMetal,fBone,fNail};
  for(size_t i=0;i+MT_COUNT<=S.mats.size();i++)if(S.mats[i].fn==fSkin){std::vector<int> r;for(int k=0;k<MT_COUNT;k++)r.push_back(int(i)+k);return r;}
  std::vector<int> r;for(int k=0;k<MT_COUNT;k++){Material m;m.fn=fs[k];m.p0=1;r.push_back(S.addMat(m));}return r;}
}}
