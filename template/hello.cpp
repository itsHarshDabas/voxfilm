// Starting point for a new video: copy this folder, then add one RegShot per shot.
//   cp -r template ~/my_video && ./build.sh ~/my_video bin/my_video && ./bin/my_video HELLO t=1 out=hello.png
#include "chars.h"
#include "env_kit.h"
using namespace vf;

namespace {
// A procedural material: a function evaluated at every ray hit. Units are blocks, colours are linear RGB.
void clayFn(const Material& m, const ShadeIn& in, Surf& s) {
  float n = fbm3(in.P * 9.f, 4, in.seed);
  s.albedo = lerp(m.a, m.b, n) * in.tint;
  s.rough = m.rough;
}

// Handles that build() fills in and animate() uses.
int spinner, lampLight;
Person villager;

void build(Scene& S) {
  // Ground: blocks from the environment kit. Block (x,y,z) fills [x,x+1] on each axis, so y=-1 puts the top at 0.
  envk::Kit kit(S);
  kit.need({"cobble", "dirt", "barrel"});
  for (int x = -7; x < 7; x++)
    for (int z = -9; z < 4; z++) kit.block(std::abs(x + .5f) < 2 ? "cobble" : "dirt", x, -1, z);
  kit.put("barrel", translate({.75f, 0, -.6f}), 1);

  // A mesh and material of your own, placed as a movable instance.
  Material clay;
  clay.fn = clayFn;
  clay.a = {.55f, .16f, .08f};
  clay.b = {.30f, .07f, .04f};
  int clayId = S.addMat(clay);
  Mesh m;
  for (int ax = 0; ax < 3; ax++)
    for (int side = 0; side < 2; side++) {
      int u = (ax + 1) % 3, v = (ax + 2) % 3;
      uint32_t base = m.P.size();
      for (int k = 0; k < 4; k++) {
        V3 p;
        p[ax] = side ? .3f : -.3f;
        p[u] = (k == 1 || k == 2) ? .3f : -.3f;
        p[v] = k >= 2 ? .3f : -.3f;
        m.P.push_back(p);
      }
      uint32_t out[6] = {0, 1, 2, 0, 2, 3}, in[6] = {0, 2, 1, 0, 3, 2};
      for (uint32_t i : side ? out : in) m.I.push_back(base + i);
      m.M.insert(m.M.end(), 2, uint16_t(clayId));
    }
  spinner = S.add(S.addMesh(m), Xf());

  PersonStyle style;
  style.seed = 4;
  villager = addPerson(S, style);

  // Warm key light and cold moonlight.
  Light lamp;
  lamp.pos = {1.2f, 2.3f, 1.6f};
  lamp.radius = .12f;
  lamp.power = V3(1, .5f, .2f) * 7.f;
  lampLight = S.addLight(lamp);
  Light moon;
  moon.type = L_SUN;
  moon.dir = normalize(V3(.5f, -.7f, -.35f));
  moon.radius = .012f;
  moon.power = V3(.42f, .6f, 1) * .6f;
  S.addLight(moon);
  S.env.fog = .03f;
  S.post.exposure = 1.6f;
}

// Must depend only on t (seconds): frames are rendered out of order and in separate chunks.
void animate(Scene& S, float t) {
  S.inst[spinner].xf = translate({.75f, 1.45f + .08f * std::sin(t * 2), -.6f}) * rotY(t) * rotX(.5f);
  S.lights[lampLight].power = V3(1, .5f, .2f) * (6.f + 2.f * noise3(V3(t * 6, 0, 0)));

  PersonPose pose;
  pose.root = translate({-.5f, 0, 0}) * rotY(.25f);
  pose.lidL = pose.lidR = 1 - smooth(.5f, .8f, t);  // eyes open
  pose.neck.y = .5f * smooth(1.0f, 1.8f, t);        // then a look towards the cube
  pose.breath = .5f + .5f * std::sin(t * 1.5f);
  posePerson(S, villager, pose, t);

  S.cam.pos = {.1f, 1.6f, 6.4f - .3f * t};
  S.cam.target = {.1f, 1.0f, 0};
  S.cam.fovY = 45 * PI / 180;
}

RegShot hello({"HELLO", 3, build, animate});
}  // namespace
