// Art-directed crack network on the Listener's porcelain (p units, head centre origin, face = +Z).
#pragma once
#include "meshkit_chars.h"
namespace vf{ namespace ck{ void crackField(V3 p,float footprint,float&w,V3&grad); float crackDist(V3 p); /*distance in p to nearest main crack*/ }}
