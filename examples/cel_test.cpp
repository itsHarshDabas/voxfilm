// Cel shading test shots. CELDAY: smooth and blocky shapes in sunlight. CELNIGHT: the street set by lantern light.
#include "chars.h"
#include "env.h"
#include "env_kit.h"
#include "cel_mats.h"
using namespace vf;
namespace {
// surface of revolution around Y from a profile of (radius, height) points, smooth normals
Mesh lathe(const std::vector<V3>& p, int mat, int n = 96) {
  Mesh m;
  int k = p.size();
  for (int i = 0; i < k; i++) {
    V3 d = p[std::min(i + 1, k - 1)] - p[std::max(i - 1, 0)], nr = normalize(V3(d.y, -d.x, 0));
    for (int j = 0; j <= n; j++) {
      float a = 2 * PI * j / n;
      m.P.push_back({p[i].x * std::cos(a), p[i].y, -p[i].x * std::sin(a)});
      m.N.push_back({nr.x * std::cos(a), nr.y, -nr.x * std::sin(a)});
    }
  }
  for (int i = 0; i + 1 < k; i++)
    for (int j = 0; j < n; j++) {
      uint32_t a = i * (n + 1) + j, b = a + n + 1;
      for (uint32_t q : {a, a + 1, b + 1, a, b + 1, b}) m.I.push_back(q);
      m.M.insert(m.M.end(), 2, uint16_t(mat));
    }
  return m;
}
Mesh torus(float R, float r, int mat) {
  std::vector<V3> p;
  for (int i = 0; i <= 48; i++) p.push_back({R + r * std::cos(2 * PI * i / 48), r * std::sin(2 * PI * i / 48), 0});
  return lathe(p, mat);
}
Mesh sphere(float r, int mat) {
  std::vector<V3> p;
  for (int i = 0; i <= 64; i++) p.push_back({r * std::sin(PI * i / 64) + 1e-5f, -r * std::cos(PI * i / 64), 0});
  return lathe(p, mat);
}
Person man;
int beach, ring;
void build(Scene& S) {
  envk::Kit k(S);
  Material g; g.fn = celtest::paint; g.rough = .9f; g.a = {.17f, .42f, .07f};
  int grass = S.addMat(g); g.a = {.62f, .47f, .27f}; int path = S.addMat(g); g.a = {.9f, .93f, .97f}; int cloud = S.addMat(g);
  auto disc = [&](float r, float h, int mat, V3 at, V3 sq = V3(1)) { S.add(S.addMesh(lathe({{1e-4f, h, 0}, {r * .5f, h, 0}, {r * .8f, h * .75f, 0}, {r, 0, 0}}, mat)), translate(at) * scale(sq)); };
  disc(40, .001f, grass, {0, -.001f, 0});
  disc(2.6f, .05f, path, {0, 0, -.4f}, {1, 1, .62f});
  int hill = S.addMesh(sphere(1, grass)), puff = S.addMesh(sphere(1, cloud));
  S.add(hill, translate({-9, -2, -22}) * scale({12, 5.f, 7})); S.add(hill, translate({9, -2, -26}) * scale({13, 6.4f, 7}));
  for (int c = 0; c < 2; c++) for (int i = 0; i < 5; i++) { int q = S.add(puff, translate(V3(c ? 6.f : -7.5f, c ? 11.5f : 14.5f, -30) + V3((i - 2) * 1.25f, .5f * h01(hash3(i, c, 1)), 0)) * scale(V3(1.1f, 1.f, 1) * (1.5f - .32f * std::abs(i - 2)))); S.inst[q].shadow = false; }
  for (int i = 0; i < 46; i++) { V3 at((h01(hash3(i, 1, 0)) - .5f) * 14, 0, -h01(hash3(i, 2, 0)) * 11 + 3.5f); if (at.x * at.x + (at.z + .4f) * (at.z + .4f) * 2.6f > 7.5f) k.put("tuft", translate(at), i); }
  k.put("barrel", translate({1.75f, 0, -1.9f}), 1);
  k.put("crate", translate({-2.1f, 0, -2.2f}) * rotY(.4f), 2);
  Material m;
  m.fn = celtest::ball; m.a = {.85f, .10f, .07f}; m.b = {.9f, .86f, .74f}; m.p1 = .5f;
  beach = S.add(S.addMesh(sphere(.5f, S.addMat(m))), Xf());
  m = {}; m.fn = celtest::paint; m.a = {.95f, .55f, .06f}; m.rough = .3f;
  ring = S.add(S.addMesh(torus(.42f, .15f, S.addMat(m))), Xf());
  m.a = {.09f, .38f, .55f}; m.p0 = 1;
  int teal = S.addMat(m);
  std::vector<V3> v;
  for (int i = 0; i <= 60; i++) { float t = i / 60.f; v.push_back({.17f + .17f * std::sin(t * 4.4f + .2f) * (1 - .35f * t) + .03f * smooth(.93f, 1, t), t * 1.05f, 0}); }
  for (int i = 0; i <= 10; i++) v.push_back({v[60].x - .035f - .004f * i, 1.05f - .05f * i, 0});
  S.add(S.addMesh(lathe(v, teal)), translate({-1.35f, 0, .3f}));
  PersonStyle st; st.seed = 4; st.top = {.55f, .09f, .07f}; st.bottom = {.09f, .13f, .32f}; st.hair = {.16f, .07f, .03f};
  man = addPerson(S, st);
  Light sun; sun.type = L_SUN; sun.dir = normalize(V3(-.62f, -.68f, -.42f)); sun.radius = .01f; sun.power = V3(1, .93f, .80f) * 2.6f;
  S.addLight(sun);
  S.env.zenith = {.10f, .30f, .75f}; S.env.horizon = {.52f, .74f, .92f}; S.env.stars = 0; S.env.fog = 0;
  S.post.vignette = .12f; S.post.bloom = .03f;
  S.cel.on = true; S.cel.shadow = {.20f, .23f, .38f}; S.cel.gi = .35f; S.cel.bands = 2;
}
void anim(Scene& S, float t) {
  float h = .5f + .75f * std::fabs(std::sin(t * 3));
  S.inst[beach].xf = translate({1.25f, h, .35f}) * rotZ(-t * 1.5f) * rotX(.5f);
  S.inst[ring].xf = translate({-1.35f, 1.62f + .05f * std::sin(t * 2), .3f}) * rotY(t) * rotX(1.1f);
  PersonPose p; p.root = translate({0, 0, -.7f}) * rotY(.18f); p.lidL = p.lidR = .12f; p.neck.y = .45f * std::sin(t * 1.2f);
  p.armR = {0, 0, 2.5f + .22f * std::sin(t * 9)}; p.elbowR = .35f; p.breath = .5f + .5f * std::sin(t * 2);
  posePerson(S, man, p, t);
  S.cam.pos = {1.1f * std::sin(t * .7f - .5f), 1.7f, 9.3f}; S.cam.target = {0, 1.3f, 0}; S.cam.fovY = 42 * PI / 180;
}
RegShot day({"CELDAY", 3, build, anim});
Anchors an;
void night(Scene& S) {
  an = buildStreet(S); PersonStyle st; st.seed = 4; man = addPerson(S, st);
  S.cel.on = true;
}
void nightA(Scene& S, float t) {
  flicker(S, an, t);
  PersonPose p; p.root = translate({.5f, 0, 5.2f}) * rotY(PI + .5f); p.lidL = p.lidR = 0; posePerson(S, man, p, t);
  S.cam.pos = {.3f + .3f * t, 1.7f, 9.5f}; S.cam.target = {0, 1.5f, 0}; S.cam.fovY = 48 * PI / 180;
}
RegShot nightShot({"CELNIGHT", 2, night, nightA});
}
