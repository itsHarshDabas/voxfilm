// REMENENCE trailer - shared contract for every sequence. Owner: lookdev agent (common/). Other agents: read, do not edit;
// ask the director (main session) for API additions. Implementations live in common/rem_*.cpp. Usage notes: common/LOOKDEV_NOTES.md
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
// Palette lights (added by lookdev). Returns the light index. K_MOON is an L_SUN: pos ignored, dir = direction the light travels.
// power 1 = the tuned default for that kind at ~2-4 blocks; K_FLASHLIGHT/K_SPOT_* are L_SPOT along dir.
enum LightKind{ K_CANDLE, K_MOON, K_SODIUM, K_BULB, K_LAMP, K_SIREN_RED, K_SIREN_BLUE, K_FLASHLIGHT, K_FILL_COOL, K_RIM_WARM, K_RIM_COOL, K_EMBER, K_SPOT_WARM, K_SPOT_COOL };
int addLamp(Scene&, LightKind, V3 pos, float power=1, V3 dir=V3(0,-1,0));
void sirens(Scene&, int redLight, int blueLight, V3 centre, float t, float power=1); // sweeps two siren lights round `centre` (police bar), alternating
// ---------- characters ----------
enum Cast{ C_CLAIRE, C_CLAIRE_TORN, C_FRIEND, C_HOST, C_HOST_SOAKED, C_GRANDMA, C_OFFICER1, C_OFFICER2, C_CROWD };
// prop / accessory slots in Actor::extra[] (instance ids, -1 = none). Toggle with Actor::show[slot] BEFORE poseActor.
enum ActorSlot{ X_CAP=0, X_GLASSES=1, X_BRIEFCASE=2, X_TEACUP=3, X_FLASHLIGHT=4, X_PISTOL=5, X_DRAPE=6, X_HOLSTER=7 };
struct Actor{ Person p; Cast who; int eyeGlowL=-1, eyeGlowR=-1; int extra[8]={-1,-1,-1,-1,-1,-1,-1,-1}; /*props: cap, glasses, briefcase, teacup, flashlight...*/
  // ---- added by lookdev (anime rig; p is a hidden villager kept only for source compatibility) ----
  bool show[8]={true,true,true,true,true,false,true,true}; // per-slot visibility (pistol starts holstered = hidden)
  int spot=-1;              // Officer 2: L_SPOT light index of the flashlight (follows the hand; on while show[X_FLASHLIGHT] && flashOn)
  bool flashOn=true; float flashPower=1;
  float pupil=1;            // pupil size: 1 normal, .25 pinpoint (T08), 1.4 dilated
  float smile=0, wide=0;    // mouth: smile -1..1 (corners), wide 0..1 (the host's too-wide grin)
  float eyeGlow=1;          // multiplies the red-eye emission (redEyes in poseActor fades the red in)
  float sc=1;               // body scale (set by addActor: friend taller, grandma small)
  int mouthI=-1, head=-1;   // instances: mouth decal, head
  std::vector<int> parts;   // anime body part instances (rig order)
  V3 skin{1}, hairCol{0};   // resolved colours
};
Actor addActor(Scene&, Cast, uint32_t seed=1);
// pose + demon eyes: redEyes 0..1 fades in the red glowing irises (Claire after rebirth, host after possession)
void poseActor(Scene&, Actor&, const PersonPose&, float t, float redEyes=0);
// World frame of a joint of the ANIME rig. USE THIS instead of personJoint(a.p,...): the anime body has longer legs / smaller head.
// names as personJoint: "head" (head centre, +Z face), "eyes" (between the eyes on the face surface, +Z out), "chest" (front surface), "neck", "pelvis",
// "handL/R" (palm centre), "wristL/R", "footL/R" (ankle), "shoulderL/R", plus "eyeL/R" (each eye centre on the surface), "mouth", "elbowL/R", "kneeL/R",
// "gripL/R" (centre of a closed fist: held props sit here, Y = along the fingers, Z = thumb side), "top" (crown of the head)
Xf actorJoint(const Actor&, const PersonPose&, const char* name, float t=0);
// ---- motion helpers (pure functions of their inputs; added by lookdev). They return a pose whose root holds only the gait bob/sway:
// place the character with  p.root = translate(pos) * rotY(yaw) * p.root;  then override any field you need (gaze, mouth, arms...).
PersonPose idlePose(float t, uint32_t seed=1, float energy=1);       // relaxed stand: breathing, slow weight shift, head drift, blinks, saccades
PersonPose walkPose(float phase, float speed=1, float t=0, uint32_t seed=1); // phase in cycles (1 cycle = 2 steps, ~0.55 cycles/s stroll, 0.9 brisk); speed .6..1.4 scales stride
PersonPose runPose(float phase, float effort=1, float t=0, uint32_t seed=1);  // sprint/run (~1.4 cycles/s): arm pump, knee lift, forward lean, open mouth
float walkStride(float speed=1);                                     // metres travelled per walk cycle (move the root by phase*walkStride to avoid foot sliding)
float runStride(float effort=1);                                     // metres per run cycle
float blinkLid(float t, uint32_t seed=1, float open=.1f);            // natural blink track: returns lid value (open most of the time, ~0.15 s blinks every 2-5 s)
PersonPose lerpPose(const PersonPose& a, const PersonPose& b, float k);   // blend every field (k is NOT eased: pass ease(x) / smooth(0,1,x))
// Free props (own instance, animate the transform yourself). Origin: cap = head centre it would sit on (worn backwards: brim to -Z);
// briefcase = handle centre (case hangs to -Y); teacup = base centre (rim up +Y, handle +X); pistol = grip centre (barrel +Z... see notes); flashlight = tail (beam along +Y)
int addCapProp(Scene&);           // friend's backwards cream cap (T11 falls into the pool)
int addBriefcaseProp(Scene&);     // host's briefcase (T07 drop)
int addTeacupProp(Scene&);        // white teacup with blue rim (T22)
int addPistolProp(Scene&);
int addFlashlightProp(Scene&);
// Demons are vf::Monster based. Astrek = thin, horned, very long fingers, lit teeth; MonsterClaire = ink skin with crimson cracks, hoodie scraps; BigDemon = scene 1 seated brute.
enum DemonKind{ D_ASTREK, D_MONSTER_CLAIRE, D_BIG };
struct Demon{ Monster m; DemonKind kind; int eyes[2]={-1,-1}; int extra[8]={-1,-1,-1,-1,-1,-1,-1,-1};
  // ---- added by lookdev: own smooth meshes on a MonsterPose-driven rig (m is hidden, kept for compatibility) ----
  std::vector<int> parts; int teeth=-1, mouth=-1; float sc=1; bool silhouette=false; /*true: everything pure black except eyes/teeth*/ };
Demon addDemon(Scene&, DemonKind);
void poseDemon(Scene&, Demon&, const MonsterPose&, float t, float eyeGlow=1);
Xf demonJoint(const Demon&, const MonsterPose&, const char* name); // "head","eyes","mouth","chest","pelvis","palmL/R","tipL/R","hornL/R","shoulderL/R"
void demonShadowOnly(Scene&, Demon&, bool on);   // true: invisible to camera but still casts shadows (wall-shadow shots T14/T21)
// ---------- darkness / ink FX (rigid instances only: meshes are fixed after build, so FX are pre-built strands/blobs that animate by transform+visibility) ----------
struct Tendrils{ std::vector<int> seg; int n=0, per=0; int sub=3; };      // n strands of `per` segments each (internally per*sub overlapping spheres for a smooth tube)
Tendrils addTendrils(Scene&, int n, int per, V3 edgeGlow);     // edgeGlow: Astrek violet hex(0x3B1A5A) or Claire crimson hex(0xC1121F)
// strand i follows a curve: base point, direction, length and phase; grow 0..1
void poseTendrils(Scene&, Tendrils&, std::function<void(int i,float u,V3&pos,float&radius)> curve, float grow);
// ---- added by lookdev. All rim-glow FX read the camera from S.cam when posed: set S.cam BEFORE calling the pose functions. ----
float glowBoost(Look);                                          // suggested emission multiplier per look (pass to *Glow args)
// Ink that pours UP from the ground (T07): a pool that spreads + columns/blobs rising. centre on the ground; amount 0..1 over time
struct InkPour{ std::vector<int> blob; std::vector<V3> off; std::vector<float> r,ph; int pool=-1; float radius=1.5f; std::vector<int> kind; std::vector<float> h; }; // blob: every animated part (kind 0 rising stream, 1 mound)
InkPour addInkPour(Scene&, V3 centre, float radius, V3 edgeGlow, int nBlobs=60, uint32_t seed=1); // nBlobs/5 lofted rising streams + nBlobs/8 bubbling mounds in a glossy pool
void poseInkPour(Scene&, InkPour&, float amount, float t);      // amount 0 = nothing, .3 pool, 1 = waist-high churning columns
// Embers: small glowing particles drifting up (Claire crimson darkness, candles). Emitter box lo..hi; rise speed m/s
struct Embers{ std::vector<int> p; V3 lo, hi; float speed=1; std::vector<V3> seed; };
Embers addEmbers(Scene&, int n, V3 lo, V3 hi, V3 col=V3(1,.30f,.10f), float glow=40, uint32_t seed=7);
void poseEmbers(Scene&, Embers&, float t, float amount=1);      // amount fades them in/out (and scales them)
// Darkness pillar (T18): stacked rim-glow rings + swirling strands that erupt from `base` up to `height`
struct Pillar{ std::vector<int> ring, strand; V3 base; float height=12, radius=1; };
Pillar addPillar(Scene&, V3 base, float radius, float height, V3 edgeGlow=V3(0), int rings=28, int strands=10);
void posePillar(Scene&, Pillar&, float erupt /*0..1*/, float t);
// Shards (breaking glass / ceramic): n pre-built shards around `centre`; poseShards explodes them with gravity. kind 0 glass (bottle), 1 ceramic (teacup white+blue)
struct Shards{ std::vector<int> s; std::vector<V3> vel, spin, off; V3 centre; float size=.1f; };
Shards addShards(Scene&, int n, V3 centre, float size, int kind, uint32_t seed=3, V3 tint=V3(1));
void poseShards(Scene&, Shards&, float tBreak /*seconds since impact, <0 = intact & hidden*/, float floorY, float slowmo=1);
// Droplets: clean teardrop drops (blood #8A0F18 or ink) flying out from `from` along dir with spread
struct Drops{ std::vector<int> d; std::vector<V3> vel; V3 from; };
Drops addDrops(Scene&, int n, V3 from, V3 dir, float speed, float spread, V3 col, uint32_t seed=5);
void poseDrops(Scene&, Drops&, float tSince, float floorY);
// Dark red pool (T11 cap lands in it / T25 floor): flat glossy blob that spreads from r0 to r1. returns instance
int addPool(Scene&, V3 centre, float radius, V3 col);           // scale x/z of S.inst[id].xf to spread it
}
