/** @file
 *	@brief Per-row logo arithmetic: vector code, compiled for SSE4.1, AVX and AVX2.
 *
 *	This file is part of DeLOGO mod and is distributed under the GNU General Public
 *	License, version 2 or later. The formulas are MakKi's.
 *	Do not build it with fast-math options: the results would no longer match.
 */
#include "simd256.h"
#include <string.h>
#include "kernel.h"

enum {
	FADE_MAX = 256,	// LOGO_FADE_MAX
	MAX_DP = 1000,	// LOGO_MAX_DP
};

namespace {
	/// Conversion constants for 8 neighbouring samples
	struct Constants {
		__m256i in_mul, in_add, in_shift;
		__m256i out_mul, out_add, out_shift;
	};
}

static inline __m256i PerSample(SampleKind kind, int y, int c)
{
	const __m256i vy = _mm256_set1_epi32(y);
	const __m256i vc = _mm256_set1_epi32(c);
	return kind==SAMPLE_Y ? vy : kind==SAMPLE_C ? vc : _mm256_blend_epi32(vy,vc,0xAA);
}

static inline void SetConstants(Constants &k, SampleKind kind)
{
	k.in_mul   = PerSample(kind, 1197,      4681);
	k.in_add   = PerSample(kind, -(299<<6), 164 - 128*4681);
	k.in_shift = PerSample(kind, 6,         8);
	k.out_mul   = PerSample(kind, 219,              7);
	k.out_add   = PerSample(kind, 383 + (16<<12),   2048*7 + 66 + (16<<7));
	k.out_shift = PerSample(kind, 12,               7);
}

template <bool erase>
static inline void Process8(unsigned char *dst, const LogoSample *lgp, __m256i fade, const Constants &k)
{
	const __m256i max_dp = _mm256_set1_epi32(MAX_DP);
	const __m256i logo = _mm256_loadu_si256((const __m256i *)lgp);

	// dp = (dp*fade + 128)/256, rounding towards zero
	__m256i dp = _mm256_srai_epi32(_mm256_slli_epi32(logo,16),16);
	dp = _mm256_add_epi32(_mm256_mullo_epi32(dp,fade), _mm256_set1_epi32(FADE_MAX/2));
	dp = _mm256_add_epi32(dp, _mm256_srli_epi32(_mm256_srai_epi32(dp,31),24));
	dp = _mm256_srai_epi32(dp,8);
	const __m256i keep = _mm256_cmpeq_epi32(dp,_mm256_setzero_si256());
	if(_mm256_movemask_epi8(keep)==-1) return;

	const __m256i c = _mm256_srai_epi32(logo,16);
	const __m256i src = _mm256_cvtepu8_epi32(_mm_loadl_epi64((const __m128i *)dst));
	__m256i v = simd_srav2_epi32(_mm256_add_epi32(_mm256_mullo_epi32(src,k.in_mul),k.in_add),k.in_shift);

	__m256i num, den;
	if(erase){
		dp = _mm256_add_epi32(dp,_mm256_cmpeq_epi32(dp,max_dp));	// 1000 -> 999
		den = _mm256_sub_epi32(max_dp,dp);
		const __m256i half = _mm256_srai_epi32(_mm256_add_epi32(den,_mm256_srli_epi32(den,31)),1);
		num = _mm256_sub_epi32(_mm256_mullo_epi32(v,max_dp),_mm256_mullo_epi32(c,dp));
		num = _mm256_add_epi32(num,half);
	}
	else{
		den = max_dp;
		num = _mm256_add_epi32(_mm256_mullo_epi32(v,_mm256_sub_epi32(max_dp,dp)),_mm256_mullo_epi32(c,dp));
		num = _mm256_add_epi32(num,_mm256_set1_epi32(MAX_DP/2));
	}
	// Exact for |num| <= 2^24: the quotient is then at least 1/|den| away from
	// any integer it does not equal, which is more than the rounding error.
	v = _mm256_cvttps_epi32(_mm256_div_ps(_mm256_cvtepi32_ps(num),_mm256_cvtepi32_ps(den)));

	v = simd_srav2_epi32(_mm256_add_epi32(_mm256_mullo_epi32(v,k.out_mul),k.out_add),k.out_shift);
	// The saturating packs below clamp to 0..255.
	v = _mm256_blendv_epi8(v,src,keep);
	__m128i r = _mm_packs_epi32(_mm256_castsi256_si128(v),_mm256_extracti128_si256(v,1));
	_mm_storel_epi64((__m128i *)dst,_mm_packus_epi16(r,r));
}

template <bool erase>
static inline void Row_Simd(unsigned char *dst, const LogoSample *lgp, int n, int fade, SampleKind kind)
{
	Constants k;
	SetConstants(k,kind);
	const __m256i vfade = _mm256_set1_epi32(fade);

	int i = 0;
	for(;i+8<=n;i+=8){
		Process8<erase>(dst+i,lgp+i,vfade,k);
	}
	if(i<n){
		// Never touch bytes outside the logo, not even to write them back:
		// another thread may own them.
		unsigned char d[8] = {0};
		LogoSample l[8] = {{0,0}};
		memcpy(d,dst+i,n-i);
		memcpy(l,lgp+i,(n-i)*sizeof(LogoSample));
		Process8<erase>(d,l,vfade,k);
		memcpy(dst+i,d,n-i);
	}
}

extern const LogoKernel KERNEL = { Row_Simd<true>, Row_Simd<false> };
