// Environments. Implemented in env_*.cpp. All sets are built once per shot; lights are added to the Scene too (night, moon + lanterns/candles).
#pragma once
#include "vf.h"
namespace vf {
struct Anchors{ // world-space reference points filled by the builders (unused ones stay 0). Document exact values in comments in env_*.cpp
  Xf bed;        // bedroom: Xf that lays a Person (root pose) on the bed on its back, head on pillow. Use as PersonPose.root
  V3 pillow,door,window; int doorLeaf=-1; /*instance*/ Xf doorClosed; V3 doorHinge; // rotate leaf about doorHinge Y by angle
  std::vector<Xf> sleepers;   // street: natural spots+orientation for sleeping villagers (seated against walls, lying). .X.. as PersonPose.root
  std::vector<int> sleeperKind; // 0 lying on back, 1 lying on side, 2 seated against a wall, legs out, 3 slumped on a bench/table
  std::vector<int> lanternLights; std::vector<int> flames; // light indices / flame instances, for flicker
  V3 caveMouth; std::vector<Xf> chairs; V3 tableTop; std::vector<int> props; int apple=-1; V3 wall;
  std::vector<V3> lanternBase; std::vector<float> lanternPhase; int quilt=-1; }; // base light powers for flicker(); quilt instance over the sleeper's legs in the bedroom
Anchors buildStreet(Scene&);   // village street running along Z from z=-28 (far, fades in fog, wooded hill with cave behind) to z=+12. Centre line x=0, 5-6 wide, cobble+dirt path, plank/timber houses both sides, 
                               // market stall, well, barrels, crates, fences, lanterns on posts, leafy trees, grass tufts. Ground top y=0.
Anchors buildBedroom(Scene&);  // x in[-3,3], z in[-3.5,3.5], floor y=0, ceiling y=3.4 with beams. bed head against the -Z wall, centred x=-.8; tall door in +Z wall (2.0 wide, 2.8 high, dark corridor behind);
                               // window in +X wall with moonbeam falling over the bed; blanket, nightstand+candle, rug, shelf, tally marks scratched in the -X wall.
Anchors buildCave(Scene&);     // exterior: rocky hillside with a black cave mouth (4 wide, 3.5 high) at origin facing +Z, gnarled trees, dead grass, scattered shoes/toys on ground, moonlight from behind-side
Anchors buildTea(Scene&);      // inside the cave: low rock ceiling, small table, 4 chairs, tin cups, teapot, candles on the table, big bare rock wall behind at -Z, good for shadow play; toy-like props
void flicker(Scene&,const Anchors&,float t,float amount=1); // animates lantern/candle lights + flames
}
