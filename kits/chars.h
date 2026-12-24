// Characters: villagers ("Person") and the monster ("Listener"). Implemented in chars_*.cpp
#pragma once
#include "vf.h"
namespace vf {
// PERSON. Blocky villager, 1.8 blocks tall. Root = point on ground between the feet; upright faces +Z, its left hand is +X.
struct PersonStyle{ uint32_t seed=1; V3 skin{.55f,.36f,.25f}, hair{.05f,.03f,.02f}, top{.25f,.07f,.05f}, bottom{.05f,.06f,.12f}; int hairStyle=0; /*0 short,1 long,2 bald+beard,3 bun,4 cap*/
  bool nightshirt=false; float scale=1; /*.62 = child*/ };
struct PersonPose{ Xf root; // whole-body placement (rotate this to lay them down)
  V3 spine{0},neck{0};      // euler radians X(pitch, + = forward/down) Y(turn) Z(tilt)
  V3 armL{0},armR{0};       // shoulder euler: X + = swings forward/up, Z + = raises away from body, Y twist
  float elbowL=0,elbowR=0;  // bend, radians >=0
  V3 legL{0},legR{0}; float kneeL=0,kneeR=0;
  float lidL=1,lidR=1;      // 1 = closed, 0 = wide open
  float gazeX=0,gazeY=0;    // -1..1  (+X = towards its left, +Y = up)
  float brow=0, mouth=0;    // brow: + = terrified raise. mouth: 0 closed .. 1 open
  float breath=0;           // 0..1 chest expansion
  float shiver=0;           // amplitude of tiny tremble (driven by t passed to pose)
  // extra controls
  V3 wristL{.05f,0,0},wristR{.05f,0,0};   // X = flex toward palm, Y = droop/raise in elbow plane (+ = same way as elbow), Z = twist
  float fingersL=.12f,fingersR=.12f;      // extra finger curl, radians (0..1.6)
  V3 footRotL{0},footRotR{0};             // X + = toes down, Y + = toes out
  float eyeShine=0; };                    // extra self-lit wetness of the whites/iris: .02-.10 keeps wide eyes readable in the dark
struct Person{ std::vector<int> parts; PersonStyle st; };
Person addPerson(Scene&,const PersonStyle&);
void posePerson(Scene&,const Person&,const PersonPose&,float t=0);
Xf personJoint(const Person&,const PersonPose&,const char* name); // world frame of "head" (centre of head cube, +Z=face),"chest" (front centre surface, +Z out),"handL","handR","footL","footR","eyes","wristL","wristR","shoulderL/R" (chest-aligned),"pelvis","neck"
Xf personJointT(const Person&,const PersonPose&,const char* name,float t);   // same, but includes the shiver at time t (identical to personJoint when shiver==0)
// MONSTER. ~3.6 blocks tall standing; usually hunched. Root = ground point under pelvis, faces +Z.
struct MonsterPose{ Xf root; float height=1; // pelvis height factor: 1 = standing, .35 = deep crouch
  V3 spine{.5f,0,0};        // total bend distributed along 4 spine segments
  V3 neck{0},head{0};       // neck (long, 3 segments) and head euler
  float jaw=0;              // 0 = shut, 1 = the whole cube head hinged open like a chest, showing the mouth
  float grin=0;             // 0 = thin closed line, 1 = grin stretched wide, teeth exposed
  V3 handL,handR;           // WORLD targets for palms (IK). its left is +X in root space
  V3 handLdir{0,-1,0},handRdir{0,-1,0}; // WORLD direction the fingers point
  V3 handLup{0,0,1},handRup{0,0,1};     // WORLD direction of back of the hand
  float curlL=.15f,curlR=.15f;          // finger curl 0 flat .. 1 fist; fingers also splay when curl<.3
  V3 elbowL{1,.3f,-1},elbowR{-1,.3f,-1};// root-space pole directions for elbows
  V3 footL{.35f,0,0},footR{-.35f,0,0};  // ROOT-space foot positions (IK), y = lift
  float breath=0,twitch=0;            // twitch: amplitude of insect-like jerks
  // extra controls
  float pointL=0,pointR=0;              // 1 = index finger straight while the others follow curl (raise curl to ~.8)
  float pinchL=0,pinchR=0;              // 1 = thumb and index closed on a wrist-thick object in front of the palm, other fingers lifted
  float tongue=0;                       // 0 resting .. 1 pushed out over the lower teeth (needs jaw > .35)
  V3 pelvis{0};                         // extra pelvis euler (root space) for crouching / crawling
  V3 kneeL{.25f,0,1},kneeR{-.25f,0,1}; }; // root-space pole directions for the knees
struct Monster{ std::vector<int> parts; };
Monster addMonster(Scene&);
void poseMonster(Scene&,const Monster&,const MonsterPose&,float t=0);
Xf monsterJoint(const Monster&,const MonsterPose&,const char* name); // "head" (centre of head cube,+Z = face),"palmL","palmR","neck","pelvis","chest","shoulderL/R","tipL/R" (index fingertip),"pinchL/R" (point held by a pinch)
Xf monsterJointT(const Monster&,const MonsterPose&,const char* name,float t); // same, but includes the twitch at time t (identical to monsterJoint when twitch==0)
}
