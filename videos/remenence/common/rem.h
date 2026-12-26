// REMENENCE trailer - shared contract for every sequence. Owner: lookdev agent (common/). Other agents: read, do not edit;
// ask the director (main session) for API additions. Implementations live in common/rem_*.cpp.
#pragma once
#include "vf.h"
#include "chars.h"
#include "env_kit.h"
namespace rem {
using namespace vf;
// ---------- colours (linear RGB from direction.md sRGB hex) ----------
V3 hex(uint32_t rgb);                       // sRGB 0xRRGGBB -> linear
// ---------- per-sequence look: cel shading + GI + AO + fog + bloom + grade ----------
enum Look{ L_UNDERWORLD, L_CARNIVAL_DUSK, L_STREET_SODIUM, L_WOODS_NIGHT, L_HOME_NIGHT, L_POLICE_NIGHT, L_PREMONITION };
void look(Scene&, Look);                    // call at the end of build(); sets S.cel, S.env, S.post. Shots may tweak afterwards.
// ---------- characters ----------
enum Cast{ C_CLAIRE, C_CLAIRE_TORN, C_FRIEND, C_HOST, C_HOST_SOAKED, C_GRANDMA, C_OFFICER1, C_OFFICER2, C_CROWD };
struct Actor{ Person p; Cast who; int eyeGlowL=-1, eyeGlowR=-1; int extra[8]={-1,-1,-1,-1,-1,-1,-1,-1}; /*props: cap, glasses, briefcase, teacup, flashlight...*/ };
Actor addActor(Scene&, Cast, uint32_t seed=1);
// pose + demon eyes: redEyes 0..1 fades in the red glowing irises (Claire after rebirth, host after possession)
void poseActor(Scene&, Actor&, const PersonPose&, float t, float redEyes=0);
// Demons are vf::Monster based. Astrek = thin, horned, very long fingers, lit teeth; MonsterClaire = ink skin with crimson cracks, hoodie scraps; BigDemon = scene 1 seated brute.
enum DemonKind{ D_ASTREK, D_MONSTER_CLAIRE, D_BIG };
struct Demon{ Monster m; DemonKind kind; int eyes[2]={-1,-1}; int extra[8]={-1,-1,-1,-1,-1,-1,-1,-1}; };
Demon addDemon(Scene&, DemonKind);
void poseDemon(Scene&, Demon&, const MonsterPose&, float t, float eyeGlow=1);
// ---------- darkness / ink FX (rigid instances only: meshes are fixed after build, so FX are pre-built strands/blobs that animate by transform+visibility) ----------
struct Tendrils{ std::vector<int> seg; int n=0, per=0; };      // n strands of `per` segments each
Tendrils addTendrils(Scene&, int n, int per, V3 edgeGlow);     // edgeGlow: Astrek violet hex(0x3B1A5A) or Claire crimson hex(0xC1121F)
// strand i follows a curve: base point, direction, length and phase; grow 0..1
void poseTendrils(Scene&, Tendrils&, std::function<void(int i,float u,V3&pos,float&radius)> curve, float grow);
}
