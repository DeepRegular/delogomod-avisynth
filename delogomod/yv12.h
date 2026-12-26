//
//	Copylight (C) 2003 MakKi
//
//	AvisynthがGPLなので、このソフトもGPLにします。
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program; if not, write to the Free Software
// Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA, or visit
// http://www.gnu.org/copyleft/gpl.html .
//
//
#ifndef ___YV12_H
#define ___YV12_H

#include "logo.h"
#include "delogo.h"

/*****************************************************************************/
/** COLOR = YV12
 *
 * struct YV12p : プログレYV12
 * struct YV12i : インタレYV12
 */
template <bool interlaced>
struct YV12 {

	typedef struct {
		short dp,c;
	} LOGO_PIXEL;

	/// Layout, for deLOGO::GetFrame
	enum { NUM_PLANES = 3 };
	static int PlaneId(int i){ return i==0 ? PLANAR_Y : i==1 ? PLANAR_U : PLANAR_V; }
	static SampleKind Kind(int i){ return i==0 ? SAMPLE_Y : SAMPLE_C; }
	static int ToSamples(int i,int x){ return i==0 ? x : x/2; }
	static int ToLines(int i,int y){ return i==0 ? y : y/2; }
	static int Width(const PVideoFrame &frame){ return frame->GetRowSize(); }

	static LOGO_PIXEL *Convert(::LOGO_PIXEL *src,::LOGO_HEADER &lgh)
	{
		bool oddx = lgh.x %2;
		if(oddx){
			lgh.x -= 1;
			lgh.w += 1;
		}
		bool oddy = lgh.y %2;
		if(oddy){
			lgh.y -= 1;
			lgh.h += 1;
		}
		bool oddw = lgh.w %2;
		if(oddw){
			lgh.w += 1;
		}
		bool oddh = lgh.h %2;
		if(oddh){
			lgh.h += 1;
		}

		LOGO_PIXEL *p = new LOGO_PIXEL[lgh.w * lgh.h * 3 / 2 + lgh.w * 2]()	/* Convert() may overrun a logo of 1-3 lines */;
		if(p==NULL){
			throw "Failed in memory allocation. - メモリ確保に失敗しました";
		}
		LOGO_PIXEL *dst = p;

		// Y
		ConvertY(dst,src,lgh,oddx,oddy,oddw,oddh);
		dst += lgh.w * lgh.h;
		ConvertU(dst,src,lgh,oddx,oddy,oddw,oddh);
		dst += lgh.w * lgh.h / 4;
		ConvertV(dst,src,lgh,oddx,oddy,oddw,oddh);

		return p;
	}

protected:

	static void ConvertU(LOGO_PIXEL *dst,::LOGO_PIXEL *src,const ::LOGO_HEADER &lgh,bool oddx,bool oddy,bool oddw,bool oddh);
	static void ConvertV(LOGO_PIXEL *dst,::LOGO_PIXEL *src,const ::LOGO_HEADER &lgh,bool oddx,bool oddy,bool oddw,bool oddh);
	static void ConvertY(LOGO_PIXEL *dst,::LOGO_PIXEL *src,const ::LOGO_HEADER &lgh,bool oddx,bool oddy,bool oddw,bool oddh)
	{
		const int w = lgh.w;
		const int srcw = w - (oddx?1:0) - (oddw?1:0);
		const int srch = lgh.h - (oddy?1:0) - (oddh?1:0);
		if(oddy){
			for(int i=w;i;--i){
				dst->dp = 0;
				++dst;
			}
		}
		for(int i=srch;i;--i){
			if(oddx){
				dst->dp = 0;
				++dst;
			}
			for(int j=srcw;j;--j){
				dst->dp = src->dp_y;
				dst->c  = src->y;
				++src;
				++dst;
			}
			if(oddw){
				dst->dp = 0;
				++dst;
			}
		}
		if(oddh){
			for(int i=w;i;--i){
				dst->dp = 0;
				++dst;
			}
		}
	}
};

typedef struct YV12<true> YV12i;
typedef struct YV12<false> YV12p;

/*---------------------------------------------------------------------------*/
namespace YV12_internal {
	struct ChromaU {
		static int DP(::LOGO_PIXEL *p){ return p->dp_cb; }
		static int Cx(::LOGO_PIXEL *p){ return p->cb; }
	};
	struct ChromaV {
		static int DP(::LOGO_PIXEL *p){ return p->dp_cr; }
		static int Cx(::LOGO_PIXEL *p){ return p->cr; }
	};

	template <class Chroma>
	struct ConvertUVp {
		static void Convert(YV12p::LOGO_PIXEL *dst,::LOGO_PIXEL *src,const ::LOGO_HEADER &lgh,bool oddx,bool oddy,bool oddw,bool oddh);
	};
	template<class Chroma>
	struct ConvertUVi {
		static void Convert(YV12i::LOGO_PIXEL *dst,::LOGO_PIXEL *src,const ::LOGO_HEADER &lgh,bool oddx,bool oddy,bool oddw,bool oddh);
	};
};

/*===========================================================================*/
template <>
inline void YV12p::ConvertU(LOGO_PIXEL *dst,::LOGO_PIXEL *src,const ::LOGO_HEADER &lgh,bool oddx,bool oddy,bool oddw,bool oddh)
{
	using namespace YV12_internal;
	ConvertUVp<ChromaU>::Convert(dst,src,lgh,oddx,oddy,oddw,oddh);
}
template <>
inline void YV12p::ConvertV(LOGO_PIXEL *dst,::LOGO_PIXEL *src,const ::LOGO_HEADER &lgh,bool oddx,bool oddy,bool oddw,bool oddh)
{
	using namespace YV12_internal;
	ConvertUVp<ChromaV>::Convert(dst,src,lgh,oddx,oddy,oddw,oddh);
}
template <>
inline void YV12i::ConvertU(LOGO_PIXEL *dst,::LOGO_PIXEL *src,const ::LOGO_HEADER &lgh,bool oddx,bool oddy,bool oddw,bool oddh)
{
	using namespace YV12_internal;
	ConvertUVi<ChromaU>::Convert(dst,src,lgh,oddx,oddy,oddw,oddh);
}
template <>
inline void YV12i::ConvertV(LOGO_PIXEL *dst,::LOGO_PIXEL *src,const ::LOGO_HEADER &lgh,bool oddx,bool oddy,bool oddw,bool oddh)
{
	using namespace YV12_internal;
	ConvertUVi<ChromaV>::Convert(dst,src,lgh,oddx,oddy,oddw,oddh);
}

/*===========================================================================*/
/** プログレYV12用
 */
template<class Chroma>
inline void YV12_internal::ConvertUVp<Chroma>::Convert(YV12p::LOGO_PIXEL *dst,::LOGO_PIXEL *src,const ::LOGO_HEADER &lgh,bool oddx,bool oddy,bool oddw,bool oddh)
{
	const int srcw = lgh.w - (oddx?1:0) - (oddw?1:0);
	const int srch = lgh.h - (oddy?1:0) - (oddh?1:0);
	const int srcw_r = (srcw - (oddx?1:0) - (oddw?1:0))/2 + (oddw?1:0);	// oddw=tの時は一個多く
	const int srch_r = (srch - (oddy?1:0) - (oddh?1:0))/2;
	::LOGO_PIXEL *s1 = src;

	if(oddy){
		if(oddx){
			dst->dp = 0;
			++dst;
			++s1;
		}
		for(int j=srcw_r;j;--j){
			dst->dp = (Chroma::DP(s1) +1)/2;
			dst->c = Chroma::Cx(s1);
			++dst;
			s1 += 2;
		}
		if(oddw){	// 多くしてる分を減
			--s1;
		}
	}
	::LOGO_PIXEL *s2 = s1 + srcw;
	for(int i=srch_r;i;--i){
		if(oddx){
			dst->dp = 0;
			++dst;
			++s1;
			++s2;
		}
		for(int j=srcw_r;j;--j){
			int dp  = Chroma::DP(s1) + Chroma::DP(s2);
			dst->dp = (dp +1)/2;
			if(dp){
				dst->c = (Chroma::Cx(s1)*Chroma::DP(s1)
						  + Chroma::Cx(s2)*Chroma::DP(s2) + (dp+1)/2) /dp;
			}
			++dst;
			s1 += 2;
			s2 += 2;
		}
		if(oddw){
			--s1;
			--s2;
		}
		s1 += srcw;
		s2 += srcw;
	}
	if(oddh){
		if(oddx){
			dst->dp = 0;
			++dst;
			++s1;
		}
		for(int j=srcw_r;j;--j){
			dst->dp = (Chroma::DP(s1) +1)/2;
			dst->c = Chroma::Cx(s1);
			++dst;
			s1 += 2;
		}
	}
}

/*---------------------------------------------------------------------------*/
/** インタレYV12用
 * インタレYV12補完
 *  h=4n+0,4n+1 -> UpperLine:LowerLine = 3:1
 *  h=4n+2,4n+3 -> UpperLine:LowerLine = 1:3
 */
template <class Chroma>
inline void YV12_internal::ConvertUVi<Chroma>::Convert(YV12i::LOGO_PIXEL *dst,::LOGO_PIXEL *src,const ::LOGO_HEADER &lgh,bool oddx,bool oddy,bool oddw,bool oddh)
{
	const int srcw = lgh.w - (oddx?1:0) - (oddw?1:0);
	const int srcw_r = (srcw - (oddx?1:0) - (oddw?1:0))/2 + (oddw?1:0);

	// & 3, not % 4: lgh.y can be negative
	const int top = (lgh.y + (oddy?1:0)) & 3;
	const int btm = (lgh.y + lgh.h - (oddh?1:0)) & 3;
	const int srch_r = (lgh.h - (top?4-top:0) - btm) / 4;


	::LOGO_PIXEL *s1, *s2;

	// 上段処理
	if(top>=2){
		::LOGO_PIXEL *s;
		if(top==3){	// y = 4n+3
			s1 = src + srcw;
			s = src;
		}
		else{	// y = 4n+2
			s1 = src + srcw * 2;
			s = src + srcw;
		}
		if(oddx){
			dst->dp = 0;
			++dst; ++s;
		}
		for(int j=srcw_r;j;--j){
			dst->dp = (Chroma::DP(s) * 3 +2)/4;
			dst->c = Chroma::Cx(s);
			++dst; s += 2;
		}
	}
	else{
		if(oddy){	// y = 4n+1
			s1 = src + srcw;
			if(oddx){
				dst->dp = 0;
				++dst; ++s1;
			}
			for(int j=srcw_r;j;--j){
				dst->dp = (Chroma::DP(s1) +2)/4;
				if(dst->dp){
					dst->c = Chroma::Cx(s1);
				}
				++dst; s1 += 2;
			}
			s1 = src;
			s2 = src + srcw * 2;
			if(oddx){
				dst->dp = 0;
				++dst; ++s1; ++s2;
			}
			for(int j=srcw_r;j;--j){
				int dp = Chroma::DP(s1) + Chroma::DP(s2) *3;
				dst->dp = (dp +2)/4;
				if(dp){
					dst->c = (Chroma::Cx(s1)*Chroma::DP(s1)
							  + Chroma::Cx(s2)*Chroma::DP(s2)*3 + (dp+1)/2) /dp;
				}
				++dst; s1 += 2; s2 += 2;
			}
			s1 = src + srcw * 3;
		}
		else{	// y = 4n
			s1 = src;
		}
	}

	// 中段処理
	s2 = s1 + srcw *2;
	for(int i=srch_r;i;--i){
		int j;
		if(oddx){
			dst->dp = 0;
			++dst; ++s1; ++s2;
		}
		for(j=srcw_r;j;--j){
			int dp = Chroma::DP(s1) *3 + Chroma::DP(s2);
			dst->dp = (dp +2)/4;
			if(dp){
				dst->c = (Chroma::Cx(s1) * Chroma::DP(s1) *3
						  + Chroma::Cx(s2) * Chroma::DP(s2)
						  + (dp+1)/2) / dp;
			}
			++dst; s1 += 2; s2 += 2;
		}
		if(oddw){
			--s1; --s2;
		}
		if(oddx){
			dst->dp = 0;
			++dst; ++s1; ++s2;
		}
		for(j=srcw_r;j;--j){
			int dp = Chroma::DP(s1) + Chroma::DP(s2) *3;
			dst->dp = (dp +2)/4;
			if(dp){
				dst->c = (Chroma::Cx(s1) * Chroma::DP(s1)
						  + Chroma::Cx(s2) * Chroma::DP(s2) *3
						  + (dp+1)/2) / dp;
			}
			++dst; s1 += 2; s2 += 2;
		}
		if(oddw){
			--s1; --s2;
		}

		s1 = s2;
		s2 = s1 + srcw *2;
	}

	// 下段処理
	if(btm==3){
		int j;
		if(oddx){
			dst->dp = 0;
			++dst; ++s1; ++s2;
		}
		for(j=srcw_r;j;--j){
			int dp = Chroma::DP(s1) *3 + Chroma::DP(s2);
			dst->dp = (dp +2)/4;
			if(dp){
				dst->c = (Chroma::Cx(s1) * Chroma::DP(s1) *3
						  + Chroma::Cx(s2) * Chroma::DP(s2)
						  + (dp+1)/2) / dp;
			}
			++dst; s1+=2; s2+=2;
		}
		if(oddw){
			--s1; --s2;
		}
		if(oddx){
			dst->dp = 0;
			++dst; ++s1; ++s2;
		}
		for(j=srcw_r;j;--j){
			dst->dp = (Chroma::DP(s1) +2)/4;
			dst->c = Chroma::Cx(s1);
			++dst; s1+=2; s2+=2;
		}
	}
	else if(btm){	// btm == 1 or 2
		if(oddx){
			dst->dp = 0;
			++dst; ++s1;
		}
		for(int j=srcw_r;j;--j){
			dst->dp = (Chroma::DP(s1) * 3 +2)/4;
			dst->c = Chroma::Cx(s1);
			++dst; s1+=2;
		}
	}
}

#endif
