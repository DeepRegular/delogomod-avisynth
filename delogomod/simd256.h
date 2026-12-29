// 256-bit vector code for CPUs without AVX2.
//
// Code written with AVX2 intrinsics includes this file instead of <immintrin.h>, after
// defining SIMD_LEVEL:
//   3  AVX2     the intrinsics as they are
//   2  AVX      256-bit floats, integers in two 128-bit halves
//   1  SSE4.1   everything in two 128-bit halves
// The results are the same, bit for bit, at every level. Only the intrinsics that are in use
// are covered; any other one fails to compile at levels 1 and 2.
// Everything here is static, so that the linker cannot mix up the levels.
#pragma once
#include <immintrin.h>

#if SIMD_LEVEL == 3

template <int K> static inline __m256i simd_splat32(__m256i v) { return _mm256_permutevar8x32_epi32(v, _mm256_set1_epi32(K)); }
// {first, v0 .. v6}
static inline __m256 simd_push_ps(__m256 v, __m128 first) {
  const __m256i idx = _mm256_setr_epi32(7, 0, 1, 2, 3, 4, 5, 6);
  return _mm256_blend_ps(_mm256_permutevar8x32_ps(v, idx), _mm256_castps128_ps256(first), 1);
}
// Shifts right by count, which must repeat after two elements.
static inline __m256i simd_srav2_epi32(__m256i v, __m256i count) { return _mm256_srav_epi32(v, count); }

#else

namespace {
struct v256i { __m128i l, h; };

#define SIMD_I2(name) inline v256i v_##name(v256i a, v256i b) { return {_mm_##name(a.l, b.l), _mm_##name(a.h, b.h)}; }
SIMD_I2(add_epi16) SIMD_I2(add_epi32) SIMD_I2(add_epi64) SIMD_I2(adds_epu8)
SIMD_I2(sub_epi16) SIMD_I2(sub_epi32) SIMD_I2(sub_epi64) SIMD_I2(subs_epu16)
SIMD_I2(mullo_epi32) SIMD_I2(mulhi_epu16) SIMD_I2(madd_epi16) SIMD_I2(sad_epu8)
SIMD_I2(min_epu8) SIMD_I2(min_epu16)
SIMD_I2(cmpeq_epi8) SIMD_I2(cmpeq_epi16) SIMD_I2(cmpeq_epi32) SIMD_I2(cmpgt_epi32)
SIMD_I2(unpacklo_epi8) SIMD_I2(unpackhi_epi8) SIMD_I2(unpacklo_epi16) SIMD_I2(unpackhi_epi16)
SIMD_I2(unpacklo_epi32) SIMD_I2(unpackhi_epi32) SIMD_I2(packs_epi32) SIMD_I2(packus_epi32) SIMD_I2(packus_epi16)
#undef SIMD_I2
inline v256i v_and_si256(v256i a, v256i b) { return {_mm_and_si128(a.l, b.l), _mm_and_si128(a.h, b.h)}; }
inline v256i v_andnot_si256(v256i a, v256i b) { return {_mm_andnot_si128(a.l, b.l), _mm_andnot_si128(a.h, b.h)}; }
inline v256i v_or_si256(v256i a, v256i b) { return {_mm_or_si128(a.l, b.l), _mm_or_si128(a.h, b.h)}; }
inline v256i v_xor_si256(v256i a, v256i b) { return {_mm_xor_si128(a.l, b.l), _mm_xor_si128(a.h, b.h)}; }
inline v256i v_abs_epi16(v256i a) { return {_mm_abs_epi16(a.l), _mm_abs_epi16(a.h)}; }
inline v256i v_blendv_epi8(v256i a, v256i b, v256i m) { return {_mm_blendv_epi8(a.l, b.l, m.l), _mm_blendv_epi8(a.h, b.h, m.h)}; }

#define SIMD_SHIFT(name) inline v256i v_##name(v256i a, int n) { return {_mm_##name(a.l, n), _mm_##name(a.h, n)}; }
SIMD_SHIFT(slli_epi16) SIMD_SHIFT(srli_epi16) SIMD_SHIFT(slli_epi32) SIMD_SHIFT(srli_epi32) SIMD_SHIFT(srai_epi32)
#undef SIMD_SHIFT
inline v256i v_srl_epi16(v256i a, __m128i n) { return {_mm_srl_epi16(a.l, n), _mm_srl_epi16(a.h, n)}; }
inline __m128i simd_srav2_128(__m128i v, __m128i count) {
  return _mm_blend_epi16(_mm_sra_epi32(v, _mm_cvtepu32_epi64(count)), _mm_sra_epi32(v, _mm_srli_epi64(count, 32)), 0xCC);
}
inline v256i simd_srav2_epi32(v256i v, v256i count) { return {simd_srav2_128(v.l, count.l), simd_srav2_128(v.h, count.h)}; }

inline v256i v_setzero_si256() { return {_mm_setzero_si128(), _mm_setzero_si128()}; }
inline v256i v_set1_epi8(char v) { const __m128i a = _mm_set1_epi8(v); return {a, a}; }
inline v256i v_set1_epi16(short v) { const __m128i a = _mm_set1_epi16(v); return {a, a}; }
inline v256i v_set1_epi32(int v) { const __m128i a = _mm_set1_epi32(v); return {a, a}; }
inline v256i v_setr_epi32(int a, int b, int c, int d, int e, int f, int g, int h) { return {_mm_setr_epi32(a, b, c, d), _mm_setr_epi32(e, f, g, h)}; }
inline v256i v_setr_epi16(short a, short b, short c, short d, short e, short f, short g, short h,
                          short i, short j, short k, short l, short m, short n, short o, short p) {
  return {_mm_setr_epi16(a, b, c, d, e, f, g, h), _mm_setr_epi16(i, j, k, l, m, n, o, p)};
}
template <class... A> inline v256i v_setr_epi8(A... a) { alignas(16) const char t[32] = {char(a)...}; return {_mm_load_si128((const __m128i*)t), _mm_load_si128((const __m128i*)(t + 16))}; }
inline v256i v_loadu_si256(const v256i* p) { return {_mm_loadu_si128((const __m128i*)p), _mm_loadu_si128((const __m128i*)p + 1)}; }
inline void v_storeu_si256(v256i* p, v256i v) { _mm_storeu_si128((__m128i*)p, v.l); _mm_storeu_si128((__m128i*)p + 1, v.h); }
inline __m128i v_castsi256_si128(v256i v) { return v.l; }
inline int v_movemask_epi8(v256i v) { return int(unsigned(_mm_movemask_epi8(v.l)) | unsigned(_mm_movemask_epi8(v.h)) << 16); }

template <int N> inline __m128i simd_half(v256i a, v256i b) { static_assert(N >= 0 && N < 4, ""); return N == 0 ? a.l : N == 1 ? a.h : N == 2 ? b.l : b.h; }
template <int I> inline v256i v_permute2x128(v256i a, v256i b) { static_assert(!(I & ~0x33), ""); return {simd_half<(I & 3)>(a, b), simd_half<(I >> 4)>(a, b)}; }
template <int I> inline v256i v_permute4x64(v256i a) {   // one element to all places
  static_assert(I == 0x00 || I == 0x55 || I == 0xAA || I == 0xFF, "");
  const __m128i s = I & 2 ? a.h : a.l, r = I & 1 ? _mm_unpackhi_epi64(s, s) : _mm_unpacklo_epi64(s, s);
  return {r, r};
}
template <int K> inline v256i simd_splat32(v256i a) { const __m128i r = _mm_shuffle_epi32(K > 3 ? a.h : a.l, (K & 3) * 0x55); return {r, r}; }
template <int I> inline v256i v_alignr(v256i a, v256i b) { return {_mm_alignr_epi8(a.l, b.l, I), _mm_alignr_epi8(a.h, b.h, I)}; }
template <int I> inline v256i v_slli_si(v256i a) { return {_mm_slli_si128(a.l, I), _mm_slli_si128(a.h, I)}; }
constexpr int simd_twice(int m) { return (m & 1) * 0x03 | (m >> 1 & 1) * 0x0C | (m >> 2 & 1) * 0x30 | (m >> 3 & 1) * 0xC0; }
template <int I> inline v256i v_blend32(v256i a, v256i b) { return {_mm_blend_epi16(a.l, b.l, simd_twice(I & 15)), _mm_blend_epi16(a.h, b.h, simd_twice(I >> 4))}; }
inline v256i v_broadcastw_epi16(__m128i a) { const __m128i r = _mm_shuffle_epi32(_mm_shufflelo_epi16(a, 0), 0); return {r, r}; }
inline v256i v_broadcastb_epi8(__m128i a) { const __m128i r = _mm_shuffle_epi8(a, _mm_setzero_si128()); return {r, r}; }

inline v256i v_cvtepu8_epi16(__m128i a) { return {_mm_cvtepu8_epi16(a), _mm_unpackhi_epi8(a, _mm_setzero_si128())}; }
inline v256i v_cvtepu8_epi32(__m128i a) { return {_mm_cvtepu8_epi32(a), _mm_cvtepu8_epi32(_mm_srli_si128(a, 4))}; }
inline v256i v_cvtepu16_epi32(__m128i a) { return {_mm_cvtepu16_epi32(a), _mm_unpackhi_epi16(a, _mm_setzero_si128())}; }
inline v256i v_cvtepi16_epi32(__m128i a) { return {_mm_cvtepi16_epi32(a), _mm_cvtepi16_epi32(_mm_srli_si128(a, 8))}; }
inline v256i v_cvtepi16_epi64(__m128i a) { return {_mm_cvtepi16_epi64(a), _mm_cvtepi16_epi64(_mm_srli_si128(a, 4))}; }
inline v256i v_cvtepu32_epi64(__m128i a) { return {_mm_cvtepu32_epi64(a), _mm_unpackhi_epi32(a, _mm_setzero_si128())}; }

#if SIMD_LEVEL == 2

inline __m256i simd_join(v256i v) { return _mm256_insertf128_si256(_mm256_castsi128_si256(v.l), v.h, 1); }
inline v256i simd_split(__m256i v) { return {_mm256_castsi256_si128(v), _mm256_extractf128_si256(v, 1)}; }
inline __m256 v_castsi256_ps(v256i v) { return _mm256_castsi256_ps(simd_join(v)); }
inline __m256d v_castsi256_pd(v256i v) { return _mm256_castsi256_pd(simd_join(v)); }
inline v256i v_castps_si256(__m256 v) { return simd_split(_mm256_castps_si256(v)); }
inline v256i v_castpd_si256(__m256d v) { return simd_split(_mm256_castpd_si256(v)); }
inline __m256 v_cvtepi32_ps(v256i v) { return _mm256_cvtepi32_ps(simd_join(v)); }
inline v256i v_cvtps_epi32(__m256 v) { return simd_split(_mm256_cvtps_epi32(v)); }
inline v256i v_cvttps_epi32(__m256 v) { return simd_split(_mm256_cvttps_epi32(v)); }
inline __m256 simd_push_ps(__m256 v, __m128 first) {
  const __m256 t = _mm256_permute_ps(v, 0x93);
  return _mm256_blend_ps(t, _mm256_permute2f128_ps(t, _mm256_castps128_ps256(first), 0x02), 0x11);
}

#elif SIMD_LEVEL == 1

struct v256 { __m128 l, h; };
struct v256d { __m128d l, h; };
#define SIMD_F2(name) inline v256 v_##name(v256 a, v256 b) { return {_mm_##name(a.l, b.l), _mm_##name(a.h, b.h)}; }
SIMD_F2(add_ps) SIMD_F2(sub_ps) SIMD_F2(mul_ps) SIMD_F2(div_ps) SIMD_F2(min_ps) SIMD_F2(max_ps)
SIMD_F2(and_ps) SIMD_F2(andnot_ps) SIMD_F2(or_ps) SIMD_F2(unpacklo_ps) SIMD_F2(unpackhi_ps)
#undef SIMD_F2
#define SIMD_D2(name) inline v256d v_##name(v256d a, v256d b) { return {_mm_##name(a.l, b.l), _mm_##name(a.h, b.h)}; }
SIMD_D2(add_pd) SIMD_D2(sub_pd) SIMD_D2(mul_pd) SIMD_D2(div_pd)
#undef SIMD_D2
inline v256 v_blendv_ps(v256 a, v256 b, v256 m) { return {_mm_blendv_ps(a.l, b.l, m.l), _mm_blendv_ps(a.h, b.h, m.h)}; }
inline v256 v_setzero_ps() { return {_mm_setzero_ps(), _mm_setzero_ps()}; }
inline v256 v_set1_ps(float v) { const __m128 a = _mm_set1_ps(v); return {a, a}; }
inline v256d v_set1_pd(double v) { const __m128d a = _mm_set1_pd(v); return {a, a}; }
inline v256 v_setr_ps(float a, float b, float c, float d, float e, float f, float g, float h) { return {_mm_setr_ps(a, b, c, d), _mm_setr_ps(e, f, g, h)}; }
inline v256 v_set_m128(__m128 h, __m128 l) { return {l, h}; }
inline v256 v_loadu_ps(const float* p) { return {_mm_loadu_ps(p), _mm_loadu_ps(p + 4)}; }
inline void v_storeu_ps(float* p, v256 v) { _mm_storeu_ps(p, v.l); _mm_storeu_ps(p + 4, v.h); }
inline __m128 v_castps256_ps128(v256 v) { return v.l; }
inline int v_movemask_ps(v256 v) { return _mm_movemask_ps(v.l) | _mm_movemask_ps(v.h) << 4; }
inline v256 v_castsi256_ps(v256i v) { return {_mm_castsi128_ps(v.l), _mm_castsi128_ps(v.h)}; }
inline v256d v_castsi256_pd(v256i v) { return {_mm_castsi128_pd(v.l), _mm_castsi128_pd(v.h)}; }
inline v256i v_castps_si256(v256 v) { return {_mm_castps_si128(v.l), _mm_castps_si128(v.h)}; }
inline v256i v_castpd_si256(v256d v) { return {_mm_castpd_si128(v.l), _mm_castpd_si128(v.h)}; }
inline v256 v_cvtepi32_ps(v256i v) { return {_mm_cvtepi32_ps(v.l), _mm_cvtepi32_ps(v.h)}; }
inline v256i v_cvtps_epi32(v256 v) { return {_mm_cvtps_epi32(v.l), _mm_cvtps_epi32(v.h)}; }
inline v256i v_cvttps_epi32(v256 v) { return {_mm_cvttps_epi32(v.l), _mm_cvttps_epi32(v.h)}; }
inline v256d v_cvtepi32_pd(__m128i v) { return {_mm_cvtepi32_pd(v), _mm_cvtepi32_pd(_mm_unpackhi_epi64(v, v))}; }
inline __m128 v_cvtpd_ps(v256d v) { return _mm_movelh_ps(_mm_cvtpd_ps(v.l), _mm_cvtpd_ps(v.h)); }
inline __m128i v_cvttpd_epi32(v256d v) { return _mm_unpacklo_epi64(_mm_cvttpd_epi32(v.l), _mm_cvttpd_epi32(v.h)); }
template <int I> inline v256 v_shuffle_ps(v256 a, v256 b) { return {_mm_shuffle_ps(a.l, b.l, I), _mm_shuffle_ps(a.h, b.h, I)}; }
template <int I> inline v256 v_round_ps(v256 a) { return {_mm_round_ps(a.l, I), _mm_round_ps(a.h, I)}; }
template <int N> inline __m128 simd_half(v256 a, v256 b) { static_assert(N >= 0 && N < 4, ""); return N == 0 ? a.l : N == 1 ? a.h : N == 2 ? b.l : b.h; }
template <int I> inline v256 v_permute2f128(v256 a, v256 b) { static_assert(!(I & ~0x33), ""); return {simd_half<(I & 3)>(a, b), simd_half<(I >> 4)>(a, b)}; }
template <int P> inline __m128 simd_cmp(__m128 a, __m128 b) {
  static_assert(P == _CMP_EQ_OQ || P == _CMP_LT_OQ || P == _CMP_LE_OQ || P == _CMP_GT_OQ || P == _CMP_GE_OQ, "");
  return P == _CMP_EQ_OQ ? _mm_cmpeq_ps(a, b) : P == _CMP_LT_OQ ? _mm_cmplt_ps(a, b) : P == _CMP_LE_OQ ? _mm_cmple_ps(a, b)
       : P == _CMP_GT_OQ ? _mm_cmpgt_ps(a, b) : _mm_cmpge_ps(a, b);
}
template <int P> inline v256 v_cmp_ps(v256 a, v256 b) { return {simd_cmp<P>(a.l, b.l), simd_cmp<P>(a.h, b.h)}; }
inline v256 simd_push_ps(v256 v, __m128 first) {
  const __m128 l = _mm_shuffle_ps(v.l, v.l, 0x93), h = _mm_shuffle_ps(v.h, v.h, 0x93);
  return {_mm_move_ss(l, first), _mm_move_ss(h, l)};
}
#else
#error SIMD_LEVEL must be 1, 2 or 3
#endif
}  // namespace

// From here on the names of the AVX2 intrinsics mean the functions above.
#define __m256i v256i
#undef _mm256_add_epi16
#define _mm256_add_epi16 v_add_epi16
#undef _mm256_add_epi32
#define _mm256_add_epi32 v_add_epi32
#undef _mm256_add_epi64
#define _mm256_add_epi64 v_add_epi64
#undef _mm256_adds_epu8
#define _mm256_adds_epu8 v_adds_epu8
#undef _mm256_sub_epi16
#define _mm256_sub_epi16 v_sub_epi16
#undef _mm256_sub_epi32
#define _mm256_sub_epi32 v_sub_epi32
#undef _mm256_sub_epi64
#define _mm256_sub_epi64 v_sub_epi64
#undef _mm256_subs_epu16
#define _mm256_subs_epu16 v_subs_epu16
#undef _mm256_mullo_epi32
#define _mm256_mullo_epi32 v_mullo_epi32
#undef _mm256_mulhi_epu16
#define _mm256_mulhi_epu16 v_mulhi_epu16
#undef _mm256_madd_epi16
#define _mm256_madd_epi16 v_madd_epi16
#undef _mm256_sad_epu8
#define _mm256_sad_epu8 v_sad_epu8
#undef _mm256_min_epu8
#define _mm256_min_epu8 v_min_epu8
#undef _mm256_min_epu16
#define _mm256_min_epu16 v_min_epu16
#undef _mm256_cmpeq_epi8
#define _mm256_cmpeq_epi8 v_cmpeq_epi8
#undef _mm256_cmpeq_epi16
#define _mm256_cmpeq_epi16 v_cmpeq_epi16
#undef _mm256_cmpeq_epi32
#define _mm256_cmpeq_epi32 v_cmpeq_epi32
#undef _mm256_cmpgt_epi32
#define _mm256_cmpgt_epi32 v_cmpgt_epi32
#undef _mm256_unpacklo_epi8
#define _mm256_unpacklo_epi8 v_unpacklo_epi8
#undef _mm256_unpackhi_epi8
#define _mm256_unpackhi_epi8 v_unpackhi_epi8
#undef _mm256_unpacklo_epi16
#define _mm256_unpacklo_epi16 v_unpacklo_epi16
#undef _mm256_unpackhi_epi16
#define _mm256_unpackhi_epi16 v_unpackhi_epi16
#undef _mm256_unpacklo_epi32
#define _mm256_unpacklo_epi32 v_unpacklo_epi32
#undef _mm256_unpackhi_epi32
#define _mm256_unpackhi_epi32 v_unpackhi_epi32
#undef _mm256_packs_epi32
#define _mm256_packs_epi32 v_packs_epi32
#undef _mm256_packus_epi32
#define _mm256_packus_epi32 v_packus_epi32
#undef _mm256_packus_epi16
#define _mm256_packus_epi16 v_packus_epi16
#undef _mm256_slli_epi16
#define _mm256_slli_epi16 v_slli_epi16
#undef _mm256_srli_epi16
#define _mm256_srli_epi16 v_srli_epi16
#undef _mm256_slli_epi32
#define _mm256_slli_epi32 v_slli_epi32
#undef _mm256_srli_epi32
#define _mm256_srli_epi32 v_srli_epi32
#undef _mm256_srai_epi32
#define _mm256_srai_epi32 v_srai_epi32
#undef _mm256_and_si256
#define _mm256_and_si256 v_and_si256
#undef _mm256_andnot_si256
#define _mm256_andnot_si256 v_andnot_si256
#undef _mm256_or_si256
#define _mm256_or_si256 v_or_si256
#undef _mm256_xor_si256
#define _mm256_xor_si256 v_xor_si256
#undef _mm256_abs_epi16
#define _mm256_abs_epi16 v_abs_epi16
#undef _mm256_blendv_epi8
#define _mm256_blendv_epi8 v_blendv_epi8
#undef _mm256_srl_epi16
#define _mm256_srl_epi16 v_srl_epi16
#undef _mm256_setzero_si256
#define _mm256_setzero_si256 v_setzero_si256
#undef _mm256_set1_epi8
#define _mm256_set1_epi8 v_set1_epi8
#undef _mm256_set1_epi16
#define _mm256_set1_epi16 v_set1_epi16
#undef _mm256_set1_epi32
#define _mm256_set1_epi32 v_set1_epi32
#undef _mm256_setr_epi32
#define _mm256_setr_epi32 v_setr_epi32
#undef _mm256_setr_epi16
#define _mm256_setr_epi16 v_setr_epi16
#undef _mm256_setr_epi8
#define _mm256_setr_epi8 v_setr_epi8
#undef _mm256_loadu_si256
#define _mm256_loadu_si256 v_loadu_si256
#undef _mm256_storeu_si256
#define _mm256_storeu_si256 v_storeu_si256
#undef _mm256_castsi256_si128
#define _mm256_castsi256_si128 v_castsi256_si128
#undef _mm256_movemask_epi8
#define _mm256_movemask_epi8 v_movemask_epi8
#undef _mm256_permute2x128_si256
#define _mm256_permute2x128_si256(a, b, i) v_permute2x128<(i)>(a, b)
#undef _mm256_permute4x64_epi64
#define _mm256_permute4x64_epi64(a, i) v_permute4x64<(i)>(a)
#undef _mm256_alignr_epi8
#define _mm256_alignr_epi8(a, b, i) v_alignr<(i)>(a, b)
#undef _mm256_slli_si256
#define _mm256_slli_si256(a, i) v_slli_si<(i)>(a)
#undef _mm256_blend_epi32
#define _mm256_blend_epi32(a, b, i) v_blend32<(i)>(a, b)
#undef _mm256_broadcastw_epi16
#define _mm256_broadcastw_epi16 v_broadcastw_epi16
#undef _mm256_broadcastb_epi8
#define _mm256_broadcastb_epi8 v_broadcastb_epi8
#undef _mm256_cvtepu8_epi16
#define _mm256_cvtepu8_epi16 v_cvtepu8_epi16
#undef _mm256_cvtepu8_epi32
#define _mm256_cvtepu8_epi32 v_cvtepu8_epi32
#undef _mm256_cvtepu16_epi32
#define _mm256_cvtepu16_epi32 v_cvtepu16_epi32
#undef _mm256_cvtepi16_epi32
#define _mm256_cvtepi16_epi32 v_cvtepi16_epi32
#undef _mm256_cvtepi16_epi64
#define _mm256_cvtepi16_epi64 v_cvtepi16_epi64
#undef _mm256_cvtepu32_epi64
#define _mm256_cvtepu32_epi64 v_cvtepu32_epi64
#undef _mm256_extracti128_si256
#define _mm256_extracti128_si256(a, i) simd_half<(i)>(a, a)
#undef _mm256_load_si256
#define _mm256_load_si256 v_loadu_si256
#undef _mm256_store_si256
#define _mm256_store_si256 v_storeu_si256
#undef _mm256_castsi256_ps
#define _mm256_castsi256_ps v_castsi256_ps
#undef _mm256_castsi256_pd
#define _mm256_castsi256_pd v_castsi256_pd
#undef _mm256_castps_si256
#define _mm256_castps_si256 v_castps_si256
#undef _mm256_castpd_si256
#define _mm256_castpd_si256 v_castpd_si256
#undef _mm256_cvtepi32_ps
#define _mm256_cvtepi32_ps v_cvtepi32_ps
#undef _mm256_cvtps_epi32
#define _mm256_cvtps_epi32 v_cvtps_epi32
#undef _mm256_cvttps_epi32
#define _mm256_cvttps_epi32 v_cvttps_epi32
#if SIMD_LEVEL == 1
#define __m256 v256
#define __m256d v256d
#undef _mm256_add_ps
#define _mm256_add_ps v_add_ps
#undef _mm256_sub_ps
#define _mm256_sub_ps v_sub_ps
#undef _mm256_mul_ps
#define _mm256_mul_ps v_mul_ps
#undef _mm256_div_ps
#define _mm256_div_ps v_div_ps
#undef _mm256_min_ps
#define _mm256_min_ps v_min_ps
#undef _mm256_max_ps
#define _mm256_max_ps v_max_ps
#undef _mm256_and_ps
#define _mm256_and_ps v_and_ps
#undef _mm256_andnot_ps
#define _mm256_andnot_ps v_andnot_ps
#undef _mm256_or_ps
#define _mm256_or_ps v_or_ps
#undef _mm256_unpacklo_ps
#define _mm256_unpacklo_ps v_unpacklo_ps
#undef _mm256_unpackhi_ps
#define _mm256_unpackhi_ps v_unpackhi_ps
#undef _mm256_add_pd
#define _mm256_add_pd v_add_pd
#undef _mm256_sub_pd
#define _mm256_sub_pd v_sub_pd
#undef _mm256_mul_pd
#define _mm256_mul_pd v_mul_pd
#undef _mm256_div_pd
#define _mm256_div_pd v_div_pd
#undef _mm256_blendv_ps
#define _mm256_blendv_ps v_blendv_ps
#undef _mm256_setzero_ps
#define _mm256_setzero_ps v_setzero_ps
#undef _mm256_set1_ps
#define _mm256_set1_ps v_set1_ps
#undef _mm256_set1_pd
#define _mm256_set1_pd v_set1_pd
#undef _mm256_setr_ps
#define _mm256_setr_ps v_setr_ps
#undef _mm256_set_m128
#define _mm256_set_m128 v_set_m128
#undef _mm256_loadu_ps
#define _mm256_loadu_ps v_loadu_ps
#undef _mm256_storeu_ps
#define _mm256_storeu_ps v_storeu_ps
#undef _mm256_castps256_ps128
#define _mm256_castps256_ps128 v_castps256_ps128
#undef _mm256_movemask_ps
#define _mm256_movemask_ps v_movemask_ps
#undef _mm256_castsi256_ps
#define _mm256_castsi256_ps v_castsi256_ps
#undef _mm256_castsi256_pd
#define _mm256_castsi256_pd v_castsi256_pd
#undef _mm256_castps_si256
#define _mm256_castps_si256 v_castps_si256
#undef _mm256_castpd_si256
#define _mm256_castpd_si256 v_castpd_si256
#undef _mm256_cvtepi32_ps
#define _mm256_cvtepi32_ps v_cvtepi32_ps
#undef _mm256_cvtps_epi32
#define _mm256_cvtps_epi32 v_cvtps_epi32
#undef _mm256_cvttps_epi32
#define _mm256_cvttps_epi32 v_cvttps_epi32
#undef _mm256_cvtepi32_pd
#define _mm256_cvtepi32_pd v_cvtepi32_pd
#undef _mm256_cvtpd_ps
#define _mm256_cvtpd_ps v_cvtpd_ps
#undef _mm256_cvttpd_epi32
#define _mm256_cvttpd_epi32 v_cvttpd_epi32
#undef _mm256_shuffle_ps
#define _mm256_shuffle_ps(a, b, i) v_shuffle_ps<(i)>(a, b)
#undef _mm256_round_ps
#define _mm256_round_ps(a, i) v_round_ps<(i)>(a)
#undef _mm256_permute2f128_ps
#define _mm256_permute2f128_ps(a, b, i) v_permute2f128<(i)>(a, b)
#undef _mm256_cmp_ps
#define _mm256_cmp_ps(a, b, i) v_cmp_ps<(i)>(a, b)
#undef _mm256_load_ps
#define _mm256_load_ps v_loadu_ps
#undef _mm256_extractf128_ps
#define _mm256_extractf128_ps(a, i) simd_half<(i)>(a, a)
#endif

#endif  // SIMD_LEVEL == 3
