// Smooth primitive meshes for sets/FX (smooth shapes cel-shade best). All take a material id. Implemented in rem_geo.cpp.
#pragma once
#include "vf.h"
namespace rem {
using namespace vf;
Mesh lathe(const std::vector<V3>& profile /*(radius,height,0)*/, int mat, int n=64);
Mesh sphere(float r, int mat, int n=48);
Mesh cylinder(float r, float h, int mat, int n=32);           // base at y=0
Mesh box(V3 half, int mat);                                     // centred
Mesh torus(float R, float r, int mat, int n=64);
void append(Mesh& a, const Mesh& b, const Xf& x=Xf());
// ---- added by lookdev ----
void smoothNormals(Mesh&);                                      // recompute area-weighted vertex normals
Mesh ellipsoid(V3 r, int mat, int n=32);                        // centred, radii r
Mesh rbox(V3 half, float round, int mat, int n=6);              // rounded box (superellipsoid-ish), centred
struct Ring{ float y, rx, rz, cz=0, cx=0; };                    // cross-section at height y: radii rx (X) / rz (Z), centre (cx, cz)
// loft along Y through rings (bottom to top), closed with a pole at each end. e: superellipse exponent (2 ellipse, 3-4 boxier)
Mesh loft(const std::vector<Ring>& rings, int mat, int n=32, float e=2);
// tube swept along points with a radius per point; flat<1 squashes the cross-section along `up`; ends closed (tip pole)
Mesh sweep(const std::vector<V3>& pts, const std::vector<float>& rad, int mat, int n=12, float flat=1, V3 up=V3(0,0,1));
V3 bez(V3 a, V3 b, V3 c, V3 d, float t);                        // cubic bezier
std::vector<V3> bezPts(V3 a, V3 b, V3 c, V3 d, int k);          // k+1 points
Mesh capsule(float r0, float r1, float len, int mat, int n=24); // limb along -Y from origin (r0 top, r1 bottom), hemispherical ends
Xf frameYZ(V3 yd, V3 zd, V3 T);                                 // orthonormal frame, Y = yd, Z close to zd
Xf eul(V3 r);                                                   // rotY*rotX*rotZ (same as the villager rig)
}
namespace rem {
// rows of vertices (each row wraps around) closed by a pole at each end; smooth normals
Mesh gridWrap(const std::vector<std::vector<V3>>& rows, V3 pBot, V3 pTop, int mat);
}
