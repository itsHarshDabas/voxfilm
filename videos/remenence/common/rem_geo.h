// Smooth primitive meshes for sets/FX (smooth shapes cel-shade best). All take a material id.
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
}
