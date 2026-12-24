// The few <cmath> / <algorithm> names that scene code uses, for the run-time GPU compiler (NVRTC), which has no standard library.
#pragma once
typedef unsigned char uint8_t; typedef unsigned short uint16_t; typedef unsigned int uint32_t; typedef int int32_t; typedef unsigned long long uint64_t;
#define VF_TABLE __constant__ const
namespace std {
#define VF_F1(n) __device__ __forceinline__ float n(float x){return ::n##f(x);}
VF_F1(sqrt) VF_F1(sin) VF_F1(cos) VF_F1(tan) VF_F1(asin) VF_F1(acos) VF_F1(atan) VF_F1(exp) VF_F1(exp2) VF_F1(log) VF_F1(log2) VF_F1(floor) VF_F1(ceil) VF_F1(round)
#undef VF_F1
__device__ __forceinline__ float fabs(float x){return ::fabsf(x);} __device__ __forceinline__ float abs(float x){return ::fabsf(x);} __device__ __forceinline__ int abs(int x){return x<0?-x:x;}
__device__ __forceinline__ float pow(float a,float b){return ::powf(a,b);} __device__ __forceinline__ float atan2(float a,float b){return ::atan2f(a,b);} __device__ __forceinline__ float fmod(float a,float b){return ::fmodf(a,b);}
template<class T> __device__ __forceinline__ constexpr T min(T a,T b){return b<a?b:a;} template<class T> __device__ __forceinline__ constexpr T max(T a,T b){return a<b?b:a;}
template<class T> __device__ __forceinline__ constexpr T clamp(T x,T a,T b){return x<a?a:b<x?b:x;} template<class T> __device__ __forceinline__ void swap(T&a,T&b){T t=a;a=b;b=t;}
}
