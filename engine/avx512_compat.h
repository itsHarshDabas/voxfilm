// Lets the 16-wide code in core_trace.cpp and core_scene.cpp build on CPUs without AVX-512 (needs AVX2 + FMA).
// Each 512-bit value becomes two 256-bit halves. Only the intrinsics the engine uses are here; with AVX-512 this file does nothing.
#pragma once
#include <immintrin.h>
#ifndef __AVX512F__
#if !defined(__AVX2__) || !defined(__FMA__)
#error "VOXFILM needs a CPU with at least AVX2 and FMA"
#endif
namespace vf512 {
struct F{ __m256 a,b; }; struct I{ __m256i a,b; }; using M=unsigned short;
inline F operator+(F x,F y){return{_mm256_add_ps(x.a,y.a),_mm256_add_ps(x.b,y.b)};}
inline F operator-(F x,F y){return{_mm256_sub_ps(x.a,y.a),_mm256_sub_ps(x.b,y.b)};}
inline F operator*(F x,F y){return{_mm256_mul_ps(x.a,y.a),_mm256_mul_ps(x.b,y.b)};}
inline F operator/(F x,F y){return{_mm256_div_ps(x.a,y.a),_mm256_div_ps(x.b,y.b)};}
inline __m256i half(M m){const __m256i bit=_mm256_setr_epi32(1,2,4,8,16,32,64,128);return _mm256_cmpeq_epi32(_mm256_and_si256(_mm256_set1_epi32(m),bit),bit);}
inline F set1(float x){__m256 v=_mm256_set1_ps(x);return{v,v};}
inline I set1i(int x){__m256i v=_mm256_set1_epi32(x);return{v,v};}
inline F load(const float*p){return{_mm256_load_ps(p),_mm256_load_ps(p+8)};}
inline void store(float*p,F x){_mm256_store_ps(p,x.a);_mm256_store_ps(p+8,x.b);}
inline F setr(float a,float b,float c,float d,float e,float f,float g,float h,float i,float j,float k,float l,float m,float n,float o,float p){return{_mm256_setr_ps(a,b,c,d,e,f,g,h),_mm256_setr_ps(i,j,k,l,m,n,o,p)};}
inline F fmadd(F x,F y,F z){return{_mm256_fmadd_ps(x.a,y.a,z.a),_mm256_fmadd_ps(x.b,y.b,z.b)};}
inline F min(F x,F y){return{_mm256_min_ps(x.a,y.a),_mm256_min_ps(x.b,y.b)};}
inline F max(F x,F y){return{_mm256_max_ps(x.a,y.a),_mm256_max_ps(x.b,y.b)};}
inline F floor(F x){return{_mm256_floor_ps(x.a),_mm256_floor_ps(x.b)};}
inline F abs(F x){const __m256 s=_mm256_castsi256_ps(_mm256_set1_epi32(0x7fffffff));return{_mm256_and_ps(x.a,s),_mm256_and_ps(x.b,s)};}
// 12-bit estimate plus one Newton step, so it is at least as accurate as rsqrt14
inline __m256 rsqrt(__m256 x){__m256 r=_mm256_rsqrt_ps(x);return _mm256_mul_ps(r,_mm256_fnmadd_ps(_mm256_mul_ps(_mm256_mul_ps(_mm256_set1_ps(.5f),x),r),r,_mm256_set1_ps(1.5f)));}
inline F rsqrt(F x){return{rsqrt(x.a),rsqrt(x.b)};}
template<int OP> inline M cmp(F x,F y){return M(_mm256_movemask_ps(_mm256_cmp_ps(x.a,y.a,OP))|_mm256_movemask_ps(_mm256_cmp_ps(x.b,y.b,OP))<<8);}
inline F pick(M m,F no,F yes){return{_mm256_blendv_ps(no.a,yes.a,_mm256_castsi256_ps(half(m))),_mm256_blendv_ps(no.b,yes.b,_mm256_castsi256_ps(half(m>>8)))};}
inline float sum(F x){__m256 v=_mm256_add_ps(x.a,x.b);__m128 q=_mm_add_ps(_mm256_castps256_ps128(v),_mm256_extractf128_ps(v,1));q=_mm_add_ps(q,_mm_movehl_ps(q,q));return _mm_cvtss_f32(_mm_add_ss(q,_mm_shuffle_ps(q,q,1)));}
inline I add(I x,I y){return{_mm256_add_epi32(x.a,y.a),_mm256_add_epi32(x.b,y.b)};}
inline I mullo(I x,I y){return{_mm256_mullo_epi32(x.a,y.a),_mm256_mullo_epi32(x.b,y.b)};}
inline I band(I x,I y){return{_mm256_and_si256(x.a,y.a),_mm256_and_si256(x.b,y.b)};}
inline I srli(I x,int n){return{_mm256_srli_epi32(x.a,n),_mm256_srli_epi32(x.b,n)};}
inline F toF(I x){return{_mm256_cvtepi32_ps(x.a),_mm256_cvtepi32_ps(x.b)};}
inline I toI(F x){return{_mm256_cvtps_epi32(x.a),_mm256_cvtps_epi32(x.b)};}
inline I truncI(F x){return{_mm256_cvttps_epi32(x.a),_mm256_cvttps_epi32(x.b)};}
// x * 2^floor(e), for exponents in the normal float range
inline __m256 scalef(__m256 x,__m256 e){__m256i i=_mm256_cvtps_epi32(_mm256_floor_ps(e));i=_mm256_min_epi32(_mm256_max_epi32(i,_mm256_set1_epi32(-126)),_mm256_set1_epi32(127));return _mm256_mul_ps(x,_mm256_castsi256_ps(_mm256_slli_epi32(_mm256_add_epi32(i,_mm256_set1_epi32(127)),23)));}
inline F scalef(F x,F e){return{scalef(x.a,e.a),scalef(x.b,e.b)};}
template<int S> inline I gather(I i,const void*p){return{_mm256_i32gather_epi32((const int*)p,i.a,S),_mm256_i32gather_epi32((const int*)p,i.b,S)};}
template<int S> inline F gather(F no,M m,I i,const void*p){return{_mm256_mask_i32gather_ps(no.a,(const float*)p,i.a,_mm256_castsi256_ps(half(m)),S),_mm256_mask_i32gather_ps(no.b,(const float*)p,i.b,_mm256_castsi256_ps(half(m>>8)),S)};}
}
#undef _mm512_setr_ps
#define __m512 vf512::F
#define __m512i vf512::I
#define __mmask16 vf512::M
#define _mm512_set1_ps(x) vf512::set1(x)
#define _mm512_setzero_ps() vf512::set1(0)
#define _mm512_setr_ps(...) vf512::setr(__VA_ARGS__)
#define _mm512_load_ps(p) vf512::load(p)
#define _mm512_store_ps(p,x) vf512::store(p,x)
#define _mm512_add_ps(x,y) ((x)+(y))
#define _mm512_sub_ps(x,y) ((x)-(y))
#define _mm512_fmadd_ps(x,y,z) vf512::fmadd(x,y,z)
#define _mm512_min_ps(x,y) vf512::min(x,y)
#define _mm512_max_ps(x,y) vf512::max(x,y)
#define _mm512_floor_ps(x) vf512::floor(x)
#define _mm512_abs_ps(x) vf512::abs(x)
#define _mm512_rsqrt14_ps(x) vf512::rsqrt(x)
#define _mm512_scalef_ps(x,e) vf512::scalef(x,e)
#define _mm512_reduce_add_ps(x) vf512::sum(x)
#define _mm512_cmp_ps_mask(x,y,op) vf512::cmp<op>(x,y)
#define _mm512_mask_mov_ps(no,m,yes) vf512::pick(m,no,yes)
#define _mm512_maskz_mov_ps(m,yes) vf512::pick(m,vf512::set1(0),yes)
#define _mm512_mask_sub_ps(no,m,x,y) vf512::pick(m,no,(x)-(y))
#define _mm512_mask_div_ps(no,m,x,y) vf512::pick(m,no,(x)/(y))
#define _mm512_mask_load_ps(no,m,p) vf512::pick(m,no,vf512::load(p))
#define _mm512_set1_epi32(x) vf512::set1i(x)
#define _mm512_add_epi32(x,y) vf512::add(x,y)
#define _mm512_mullo_epi32(x,y) vf512::mullo(x,y)
#define _mm512_and_si512(x,y) vf512::band(x,y)
#define _mm512_srli_epi32(x,n) vf512::srli(x,n)
#define _mm512_cvtepi32_ps(x) vf512::toF(x)
#define _mm512_cvtps_epi32(x) vf512::toI(x)
#define _mm512_cvttps_epi32(x) vf512::truncI(x)
#define _mm512_i32gather_epi32(i,p,s) vf512::gather<s>(i,p)
#define _mm512_mask_i32gather_ps(no,m,i,p,s) vf512::gather<s>(no,m,i,p)
#endif
