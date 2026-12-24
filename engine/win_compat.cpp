#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include "win_compat.h"
// peak working set, the counterpart of ru_maxrss. Pages Windows compressed or paged out are not in it.
double peakRamGB(){PROCESS_MEMORY_COUNTERS m{};return K32GetProcessMemoryInfo(GetCurrentProcess(),&m,sizeof m)?m.PeakWorkingSetSize/1073741824.:0;}
void*dllOpen(const char*n){return(void*)LoadLibraryA(n);}
void*dllSym(void*h,const char*n){return(void*)GetProcAddress((HMODULE)h,n);}
#endif
