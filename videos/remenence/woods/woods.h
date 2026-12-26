// WOODS sequence (T12-T19): shared night-forest set + helpers. Owner: woods agent.
#pragma once
#include "rem_int.h"
#include "woods_mats.h"
namespace wd {
using namespace vf;
using namespace rem;
struct Tree{ int inst=-1; V3 base; float yaw=0, sc=1; int var=0; Xf xf; };
struct WoodsOpt{
  V3 lo{-30,0,-45}, hi{30,0,15};          // xz area for scattered trees
  float cell=3.3f, fill=.82f; uint32_t seed=11;
  std::function<bool(float,float)> keep;  // trim to what the camera sees (x,z) -> keep tree
  std::vector<V3> clear;                  // clearings (x, z, radius): no scattered trees
  V3 leafLo{-12,0,-20}, leafHi{12,0,8};   // ground leaf patches area
  bool canopy=true, bushes=true; int nBush=18; float groundR=90;
  float leafDensity=1;                    // patch fill
};
struct Woods{ std::vector<Tree> trees; int ground=-1; std::vector<int> leafPatch; int barkMat=-1, leafMat=-1, folMat=-1, flyLeafMesh=-1; std::vector<int> treeMesh; std::vector<int> bush; };
Woods buildWoods(Scene&, const WoodsOpt&);
int  addTree(Scene&, Woods&, V3 base, float yaw, float sc, int var);        // extra hand-placed tree (index into W.trees)
int  addHeroTrunk(Scene&, Woods&, V3 base, float yaw, float radius, float flatten); // big old flattened trunk (T14 shadow wall)
void bendTree(Scene&, Woods&, int i, V3 centre, float ang);                  // tilt tree i away from centre by ang (rad), pivot at its base
int  addLog(Scene&, Woods&, V3 a, V3 b, float r);                           // fallen log
int  addMoonDisc(Scene&, V3 col, float emit);                                // flat disc radius 1 facing +Z (scale/orient yourself)
int  addShaft(Scene&, V3 target, V3 dir, float dist, float halfAngle, float power, V3 col=V3(.62f,.78f,1.f)); // spot "moon shaft" aimed at target, travelling along dir
// loose leaves (falling / blown): individual instances
struct Leaves{ std::vector<int> id; std::vector<V3> p0, vel, spin; std::vector<float> ph; };
Leaves addLeaves(Scene&, Woods&, int n, V3 lo, V3 hi, uint32_t seed);
void poseFalling(Scene&, Leaves&, float tl);                                 // flutter down (loop inside box); tl = leaf clock (freeze it to stop them)
Xf fallXf(const Leaves&, int i, float tl);
// misc
float shake(float t, float seed, float freq);                                // smooth noise -1..1
Xf lookXf(V3 pos, V3 target);
V3 moonDirFromTravel(V3 travel);
extern V3 LEAFPAL[6];
}
