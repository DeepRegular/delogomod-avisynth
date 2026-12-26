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
#ifndef ___YUY2_H
#define ___YUY2_H

#include "logo.h"
#include "delogo.h"

/// COLOR = YUY2
struct YUY2 {
	typedef struct {
		short dp_y1, y1;
		short dp_u,  u;
		short dp_y2, y2;
		short dp_v,  v;
	} LOGO_PIXEL;

	/// Layout, for deLOGO::GetFrame. A sample is one byte, so two per pixel.
	enum { NUM_PLANES = 1 };
	static int PlaneId(int){ return 0; }
	static SampleKind Kind(int){ return SAMPLE_YUY2; }
	static int ToSamples(int,int x){ return x*2; }
	static int ToLines(int,int y){ return y; }
	static int Width(const PVideoFrame &frame){ return frame->GetRowSize()/2; }

	static LOGO_PIXEL *Convert(::LOGO_PIXEL *src,::LOGO_HEADER &lgh)
	{
		int srcw = lgh.w;
		bool oddx = lgh.x % 2;
		if(oddx){
			lgh.x -= 1;
			lgh.w += 1;
			--srcw;
		}
		bool oddw = lgh.w % 2;
		if(oddw){
			lgh.w += 1;
			--srcw;
		}

		LOGO_PIXEL *p  = new LOGO_PIXEL[lgh.w/2 * lgh.h]();
		if(p==NULL){
			throw "Failed in memory allocation. - メモリ確保に失敗しました";
		}
		LOGO_PIXEL *dst = p;

		for(int i=lgh.h;i;--i){
			if(oddx){
				dst->dp_y1 = dst->dp_u = dst->dp_v = 0;
				dst->dp_y2 = src->dp_y; dst->y2 = src->y;
				++dst;
				++src;
			}
			for(int j=srcw/2;j;--j){
				dst->dp_y1 = src[0].dp_y; dst->y1 = src[0].y;
				dst->dp_u = src[0].dp_cb; dst->u = src[0].cb;
				dst->dp_v = src[0].dp_cr; dst->v = src[0].cr;
				dst->dp_y2 = src[1].dp_y; dst->y2 = src[1].y;
				++dst;
				src += 2;
			}
			if(oddw){
				dst->dp_y1 = src->dp_y; dst->y1 = src->y;
				dst->dp_u = src->dp_cb; dst->u = src->cb;
				dst->dp_v = src->dp_cr; dst->v = src->cr;
				dst->dp_y2 = dst->y2 = 0;
				++src;
				++dst;
			}
		}
		return p;
	}
};

#endif
