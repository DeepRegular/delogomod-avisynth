/** @file
 *	@brief Per-row logo arithmetic: portable reference code.
 *
 *	This file is part of DeLOGO mod and is distributed under the GNU General Public
 *	License, version 2 or later. The formulas are MakKi's.
 *	Do not build it with fast-math options: the results would no longer match.
 */
#include <stdlib.h>
#include "kernel.h"

enum {
	FADE_MAX = 256,	// LOGO_FADE_MAX
	MAX_DP = 1000,	// LOGO_MAX_DP
};

/*---------------------------------------------------------------------------*/
/* Portable version */

static inline int Clamp255(int n){ return n<0 ? 0 : n>255 ? 255 : n; }

static inline int YtoAUY(int y){ return ((y*1197)>>6) - 299; }
static inline int CtoAUC(int c){ return (c*4681 - 128*4681 +164)>>8; }
// Extreme logo data can overflow here. Wrap around, as the vector versions do.
static inline int AUYtoY(int y){ return Clamp255((int)((unsigned)y*219u + 383u + (16u<<12))>>12); }
static inline int AUCtoC(int c){ return Clamp255((int)((unsigned)c*7u + 2048u*7u + 66u + (16u<<7))>>7); }

template <bool erase>
static inline void Row_C(unsigned char *dst, const LogoSample *lgp, int n, int fade, SampleKind kind)
{
	for(int i=0;i<n;++i){
		int dp = (lgp[i].dp * fade + FADE_MAX/2)/FADE_MAX;
		if(!dp) continue;

		const bool luma = kind==SAMPLE_Y || (kind==SAMPLE_YUY2 && !(i&1));
		int v = luma ? YtoAUY(dst[i]) : CtoAUC(dst[i]);
		if(erase){
			if(dp==MAX_DP) --dp;
			v = (v*MAX_DP - lgp[i].c*dp + (MAX_DP-dp)/2) / (MAX_DP-dp);
		}
		else{
			v = (v*(MAX_DP-dp) + lgp[i].c*dp + MAX_DP/2) / MAX_DP;
		}
		dst[i] = (unsigned char)(luma ? AUYtoY(v) : AUCtoC(v));
	}
}

void EraseRow_C(unsigned char *dst, const LogoSample *lgp, int n, int fade, SampleKind kind)
{
	Row_C<true>(dst,lgp,n,fade,kind);
}
void AddRow_C(unsigned char *dst, const LogoSample *lgp, int n, int fade, SampleKind kind)
{
	Row_C<false>(dst,lgp,n,fade,kind);
}

bool FitsSimd(bool erase, const LogoSample &s)
{
	const int MAX_AU = 4470;	// largest |YtoAUY()| and |CtoAUC()|
	const int dp = abs((int)s.dp);
	const int color = dp * abs((int)s.c);
	const int base = erase ? MAX_AU*MAX_DP + (MAX_DP+dp)/2
						   : MAX_AU*(MAX_DP+dp) + MAX_DP/2;
	return color <= (1<<24) - base;	// base < 2^28, so nothing overflows
}
