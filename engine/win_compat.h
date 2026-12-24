// Windows (MinGW-w64) stand-ins for the few POSIX calls the engine makes. Empty on other systems.
#pragma once
#ifdef _WIN32
#include <cstdio>
#include <malloc.h>
#include <direct.h>
#define VF_Q "\""            // cmd.exe only understands double quotes
#define VF_POPEN_W "wb"      // text mode would turn every 0x0A byte of a frame into 0x0D 0x0A
inline void*alignedAlloc(size_t a,size_t n){return _aligned_malloc(n,a);}
inline void alignedFree(void*p){_aligned_free(p);}
inline int makeDir(const char*p){return _mkdir(p);}
double peakRamGB();          // win_compat.cpp
void*dllOpen(const char*);void*dllSym(void*,const char*);
#else
#include <cstdlib>
#include <sys/stat.h>
inline int makeDir(const char*p){return mkdir(p,0755);}
#define VF_Q "'"
#define VF_POPEN_W "w"
inline void*alignedAlloc(size_t a,size_t n){return aligned_alloc(a,n);}
inline void alignedFree(void*p){free(p);}
#endif
