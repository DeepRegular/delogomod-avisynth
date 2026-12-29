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
// 改変バージョン by putin 2014
//
/** @file
 *	@brief 基底クラス
 */
#pragma once

#include <windows.h>
#include <math.h>
#include <exception>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include "avisynth.h"
#include "logo.h"
#include "kernel.h"
#include "script.cpp"

/// The best vector code for this CPU, or NULL
static inline const LogoKernel *PickKernel(int cpu)
{
	return (cpu & CPUF_AVX2) ? &kernel_avx2 : (cpu & CPUF_AVX) ? &kernel_avx
		: (cpu & CPUF_SSE4_1) ? &kernel_sse41 : NULL;
}

enum {
	LOGO_FADE_MAX = 256,	/// フェード時の不透明度最大値
	LOGO_DEFAULT_DEPTH = 128,	/// 不透明度（深度）初期値
};

/*---------------------------------------------------------------------------*/
/** TYPE
 *@{
 */
/// for EraseLOGO
struct Erase {
	static const char *Name(void){ return "EraseLOGOmod"; }
	enum { ERASE = 1 };
};
/// for AddLOGO
struct Add {
	static const char *Name(void){ return "AddLOGOmod"; }
	enum { ERASE = 0 };
};
//@}

/// 配列ポインタ管理用auto_ptr
template<class T>
class aptr{
	T *ptr;
	aptr(const aptr<T> &);
public:
	aptr(void):ptr(NULL){}
	~aptr(){ delete[] ptr; }
	aptr<T> &operator =(T *t){
		delete[] ptr; ptr=t; return *this;
	}
	aptr<T> &operator =(aptr<T> &t){
		delete[] ptr; ptr=t.ptr; t.ptr=NULL; return *this;
	}
	T* get(void){ return ptr; }
	bool operator ==(T* t){ return ptr==t; }
};

/*****************************************************************************/
/** One logo of the file, converted for the color space. Never changes once
 *	it has been loaded, so filters and threads can share it.
 */
template <class COLOR>
class Logo {
public:
	/// Range of the samples in a row that are not fully transparent
	struct Span { int first, last; };
	/// One plane of the logo
	struct Plane {
		const LogoSample *data;
		int pitch;
		std::vector<Span> rows;
	};
	::LOGO_HEADER lgh;
	Plane planes[COLOR::NUM_PLANES];
	bool fits_simd[2];	///< [0]: AddLOGO, [1]: EraseLOGO

	/// How to modify the logo
	struct Adjust { int pos_x, pos_y, depth, y, u, v; };

	/// h の現在位置からピクセル情報を読み込む
	Logo(HANDLE h,const ::LOGO_HEADER &header,const Adjust &a) : lgh(header)
	{
		aptr<::LOGO_PIXEL> srcdata;
		srcdata = new ::LOGO_PIXEL[(lgh.h+PAD_ROWS) * lgh.w]();
		DWORD readed = 0;
		ReadFile(h,srcdata.get(),DWORD(LOGO_PIXELSIZE(&lgh)),&readed,NULL);

		// 位置、深度調節
		if(a.pos_x!=0 || a.pos_y!=0 || a.depth!=LOGO_DEFAULT_DEPTH){
			AdjustLogo(srcdata,lgh,a.pos_x,a.pos_y,a.depth);
		}
		// 色調節
		if(a.y || a.u || a.v){
			ColorTuning(srcdata,lgh,a.y,a.u,a.v);
		}
		// COLOR::Convertはロゴデータをnew[]して返す
		logodata = COLOR::Convert(srcdata.get(),lgh);
		PreparePlanes();
	}

private:
	/// Convert() can look a little past the last line of a logo
	enum { PAD_ROWS = 4 };

	aptr<typename COLOR::LOGO_PIXEL> logodata;

	/// Find the visible part of each row, and whether the vector code can be used
	void PreparePlanes(void)
	{
		fits_simd[0] = fits_simd[1] = true;
		const LogoSample *p = reinterpret_cast<const LogoSample *>(logodata.get());
		for(int i=0;i<COLOR::NUM_PLANES;++i){
			const int w = COLOR::ToSamples(i,lgh.w);
			const int h = COLOR::ToLines(i,lgh.h);
			planes[i].data = p;
			planes[i].pitch = w;
			planes[i].rows.resize(h);
			for(int y=0;y<h;++y,p+=w){
				Span s = {w,0};
				for(int x=0;x<w;++x){
					if(p[x].dp==0) continue;
					if(s.last==0) s.first = x & ~3;	// YUY2 needs a multiple of 4
					s.last = x+1;
					// Every sane logo passes this, which is much quicker to check.
					if(abs(p[x].dp)<=1000 && abs(p[x].c)<=4096) continue;
					if(!FitsSimd(false,p[x])) fits_simd[0] = false;
					if(!FitsSimd(true,p[x])) fits_simd[1] = false;
				}
				planes[i].rows[y] = s;
			}
		}
	}

	/// 位置・深度調節
	static void AdjustLogo(aptr<::LOGO_PIXEL> &logodata,::LOGO_HEADER &lgh,int x,int y,int depth)
	{

		int adjx,adjy;
		if(x>=0){
			lgh.x = lgh.x + int(x/4);
			adjx = x %4;
		}
		else{
			lgh.x = lgh.x + int((x-3)/4);
			adjx = (4+ (x%4)) %4;
		}
		if(y>=0){
			lgh.y = lgh.y + int(y/4);
			adjy = y % 4;
		}
		else{
			lgh.y = lgh.y + int((y-3)/4);
			adjy = (4+ (y%4)) %4;
		}

		if(depth==LOGO_DEFAULT_DEPTH && adjx==0 && adjy==0) return;

		int pitch = lgh.w;
		// 1/4単位調節のため、1増やす
		int w = ++lgh.w;
		int h = ++lgh.h;

		aptr<::LOGO_PIXEL> dstdata;
		dstdata = new ::LOGO_PIXEL[(lgh.h+PAD_ROWS) * (lgh.w+1)]();
		if(dstdata==NULL){
			throw "Failed on memory allocation. - メモリ確保に失敗しました";
		}

		::LOGO_PIXEL *df = logodata.get();
		::LOGO_PIXEL *ex = dstdata.get();
		int i,j;

		//----------------------------------------------------- 一番上の列
		ex[0].dp_y  = df[0].dp_y *(4-adjx)*(4-adjy)*depth/128/16;	// 左端
		ex[0].dp_cb = df[0].dp_cb*(4-adjx)*(4-adjy)*depth/128/16;
		ex[0].dp_cr = df[0].dp_cr*(4-adjx)*(4-adjy)*depth/128/16;
		ex[0].y  = df[0].y;
		ex[0].cb = df[0].cb;
		ex[0].cr = df[0].cr;
		for(i=1;i<w-1;i++){									//中
			// Y
			ex[i].dp_y = (df[i-1].dp_y*adjx*(4-adjy)
						  + df[i].dp_y*(4-adjx)*(4-adjy)) *depth/128/16;
			if(ex[i].dp_y)
				ex[i].y  = (df[i-1].y*Abs(df[i-1].dp_y)*adjx*(4-adjy)
							+ df[i].y * Abs(df[i].dp_y)*(4-adjx)*(4-adjy))
					/(Abs(df[i-1].dp_y)*adjx*(4-adjy) + Abs(df[i].dp_y)*(4-adjx)*(4-adjy));
			// Cb
			ex[i].dp_cb = (df[i-1].dp_cb*adjx*(4-adjy)
						   + df[i].dp_cb*(4-adjx)*(4-adjy)) *depth/128/16;
			if(ex[i].dp_cb)
				ex[i].cb = (df[i-1].cb*Abs(df[i-1].dp_cb)*adjx*(4-adjy)
							+ df[i].cb * Abs(df[i].dp_cb)*(4-adjx)*(4-adjy))
					/ (Abs(df[i-1].dp_cb)*adjx*(4-adjy)+Abs(df[i].dp_cb)*(4-adjx)*(4-adjy));
			// Cr
			ex[i].dp_cr = (df[i-1].dp_cr*adjx*(4-adjy)
						   + df[i].dp_cr*(4-adjx)*(4-adjy)) *depth/128/16;
			if(ex[i].dp_cr)
				ex[i].cr = (df[i-1].cr*Abs(df[i-1].dp_cr)*adjx*(4-adjy)
							+ df[i].cr * Abs(df[i].dp_cr)*(4-adjx)*(4-adjy))
					/ (Abs(df[i-1].dp_cr)*adjx*(4-adjy)+Abs(df[i].dp_cr)*(4-adjx)*(4-adjy));
		}
		ex[i].dp_y  = df[i-1].dp_y * adjx *(4-adjy)*depth/128/16;	// 右端
		ex[i].dp_cb = df[i-1].dp_cb* adjx *(4-adjy)*depth/128/16;
		ex[i].dp_cr = df[i-1].dp_cr* adjx *(4-adjy)*depth/128/16;
		ex[i].y  = df[i-1].y;
		ex[i].cb = df[i-1].cb;
		ex[i].cr = df[i-1].cr;

		//----------------------------------------------------------- 中
		for(j=1;j<h-1;j++){
			// 輝度Y		//---------------------- 左端
			ex[j*w].dp_y = (df[(j-1)*pitch].dp_y*(4-adjx)*adjy
							+ df[j*pitch].dp_y*(4-adjx)*(4-adjy)) *depth/128/16;
			if(ex[j*w].dp_y)
				ex[j*w].y = (df[(j-1)*pitch].y*Abs(df[(j-1)*pitch].dp_y)*(4-adjx)*adjy
							 + df[j*pitch].y*Abs(df[j*pitch].dp_y)*(4-adjx)*(4-adjy))
					/ (Abs(df[(j-1)*pitch].dp_y)*(4-adjx)*adjy+Abs(df[j*pitch].dp_y)*(4-adjx)*(4-adjy));
			// 色差(青)Cb
			ex[j*w].dp_cb = (df[(j-1)*pitch].dp_cb*(4-adjx)*adjy
							 + df[j*pitch].dp_cb*(4-adjx)*(4-adjy)) *depth/128/ 16;
			if(ex[j*w].dp_cb)
				ex[j*w].cb = (df[(j-1)*pitch].cb*Abs(df[(j-1)*pitch].dp_cb)*(4-adjx)*adjy
							  + df[j*pitch].cb*Abs(df[j*pitch].dp_cb)*(4-adjx)*(4-adjy))
					/ (Abs(df[(j-1)*pitch].dp_cb)*(4-adjx)*adjy+Abs(df[j*pitch].dp_cb)*(4-adjx)*(4-adjy));
			// 色差(赤)Cr
			ex[j*w].dp_cr = (df[(j-1)*pitch].dp_cr*(4-adjx)*adjy
							 + df[j*pitch].dp_cr*(4-adjx)*(4-adjy)) *depth/128/ 16;
			if(ex[j*w].dp_cr)
				ex[j*w].cr = (df[(j-1)*pitch].cr*Abs(df[(j-1)*pitch].dp_cr)*(4-adjx)*adjy
							  + df[j*pitch].cr*Abs(df[j*pitch].dp_cr)*(4-adjx)*(4-adjy))
					/ (Abs(df[(j-1)*pitch].dp_cr)*(4-adjx)*adjy+Abs(df[j*pitch].dp_cr)*(4-adjx)*(4-adjy));
			for(i=1;i<w-1;i++){	//------------------ 中
				// Y
				ex[j*w+i].dp_y = (df[(j-1)*pitch+i-1].dp_y*adjx*adjy
								  + df[(j-1)*pitch+i].dp_y*(4-adjx)*adjy
								  + df[j*pitch+i-1].dp_y*adjx*(4-adjy)
								  + df[j*pitch+i].dp_y*(4-adjx)*(4-adjy) ) *depth/128/16;
				if(ex[j*w+i].dp_y)
					ex[j*w+i].y = (df[(j-1)*pitch+i-1].y*Abs(df[(j-1)*pitch+i-1].dp_y)*adjx*adjy
								   + df[(j-1)*pitch+i].y*Abs(df[(j-1)*pitch+i].dp_y)*(4-adjx)*adjy
								   + df[j*pitch+i-1].y*Abs(df[j*pitch+i-1].dp_y)*adjx*(4-adjy)
								   + df[j*pitch+i].y*Abs(df[j*pitch+i].dp_y)*(4-adjx)*(4-adjy) )
						/ (Abs(df[(j-1)*pitch+i-1].dp_y)*adjx*adjy + Abs(df[(j-1)*pitch+i].dp_y)*(4-adjx)*adjy
						   + Abs(df[j*pitch+i-1].dp_y)*adjx*(4-adjy)+Abs(df[j*pitch+i].dp_y)*(4-adjx)*(4-adjy));
				// Cb
				ex[j*w+i].dp_cb = (df[(j-1)*pitch+i-1].dp_cb*adjx*adjy
								   + df[(j-1)*pitch+i].dp_cb*(4-adjx)*adjy
								   + df[j*pitch+i-1].dp_cb*adjx*(4-adjy)
								   + df[j*pitch+i].dp_cb*(4-adjx)*(4-adjy) ) *depth/128/16;
				if(ex[j*w+i].dp_cb)
					ex[j*w+i].cb = (df[(j-1)*pitch+i-1].cb*Abs(df[(j-1)*pitch+i-1].dp_cb)*adjx*adjy
									+ df[(j-1)*pitch+i].cb*Abs(df[(j-1)*pitch+i].dp_cb)*(4-adjx)*adjy
									+ df[j*pitch+i-1].cb*Abs(df[j*pitch+i-1].dp_cb)*adjx*(4-adjy)
									+ df[j*pitch+i].cb*Abs(df[j*pitch+i].dp_cb)*(4-adjx)*(4-adjy) )
						/ (Abs(df[(j-1)*pitch+i-1].dp_cb)*adjx*adjy + Abs(df[(j-1)*pitch+i].dp_cb)*(4-adjx)*adjy
						   + Abs(df[j*pitch+i-1].dp_cb)*adjx*(4-adjy) + Abs(df[j*pitch+i].dp_cb)*(4-adjx)*(4-adjy));
				// Cr
				ex[j*w+i].dp_cr = (df[(j-1)*pitch+i-1].dp_cr*adjx*adjy
								   + df[(j-1)*pitch+i].dp_cr*(4-adjx)*adjy
								   + df[j*pitch+i-1].dp_cr*adjx*(4-adjy)
								   + df[j*pitch+i].dp_cr*(4-adjx)*(4-adjy) ) *depth/128/16;
				if(ex[j*w+i].dp_cr)
					ex[j*w+i].cr = (df[(j-1)*pitch+i-1].cr*Abs(df[(j-1)*pitch+i-1].dp_cr)*adjx*adjy
									+ df[(j-1)*pitch+i].cr*Abs(df[(j-1)*pitch+i].dp_cr)*(4-adjx)*adjy
									+ df[j*pitch+i-1].cr*Abs(df[j*pitch+i-1].dp_cr)*adjx*(4-adjy)
									+ df[j*pitch+i].cr*Abs(df[j*pitch+i].dp_cr)*(4-adjx)*(4-adjy) )
						/ (Abs(df[(j-1)*pitch+i-1].dp_cr)*adjx*adjy +Abs(df[(j-1)*pitch+i].dp_cr)*(4-adjx)*adjy
						   + Abs(df[j*pitch+i-1].dp_cr)*adjx*(4-adjy)+Abs(df[j*pitch+i].dp_cr)*(4-adjx)*(4-adjy));
			}
			// Y		//----------------------- 右端
			ex[j*w+i].dp_y = (df[(j-1)*pitch+i-1].dp_y*adjx*adjy
							  + df[j*pitch+i-1].dp_y*adjx*(4-adjy)) *depth/128/ 16;
			if(ex[j*w+i].dp_y)
				ex[j*w+i].y = (df[(j-1)*pitch+i-1].y*Abs(df[(j-1)*pitch+i-1].dp_y)*adjx*adjy
							   + df[j*pitch+i-1].y*Abs(df[j*pitch+i-1].dp_y)*adjx*(4-adjy))
					/ (Abs(df[(j-1)*pitch+i-1].dp_y)*adjx*adjy+Abs(df[j*pitch+i-1].dp_y)*adjx*(4-adjy));
			// Cb
			ex[j*w+i].dp_cb = (df[(j-1)*pitch+i-1].dp_cb*adjx*adjy
							   + df[j*pitch+i-1].dp_cb*adjx*(4-adjy)) *depth/128/ 16;
			if(ex[j*w+i].dp_cb)
				ex[j*w+i].cb = (df[(j-1)*pitch+i-1].cb*Abs(df[(j-1)*pitch+i-1].dp_cb)*adjx*adjy
								+ df[j*pitch+i-1].cb*Abs(df[j*pitch+i-1].dp_cb)*adjx*(4-adjy))
					/ (Abs(df[(j-1)*pitch+i-1].dp_cb)*adjx*adjy+Abs(df[j*pitch+i-1].dp_cb)*adjx*(4-adjy));
			// Cr
			ex[j*w+i].dp_cr = (df[(j-1)*pitch+i-1].dp_cr*adjx*adjy
							   + df[j*pitch+i-1].dp_cr*adjx*(4-adjy)) *depth/128/ 16;
			if(ex[j*w+i].dp_cr)
				ex[j*w+i].cr = (df[(j-1)*pitch+i-1].cr*Abs(df[(j-1)*pitch+i-1].dp_cr)*adjx*adjy
								+ df[j*pitch+i-1].cr*Abs(df[j*pitch+i-1].dp_cr)*adjx*(4-adjy))
					/ (Abs(df[(j-1)*pitch+i-1].dp_cr)*adjx*adjy+Abs(df[j*pitch+i-1].dp_cr)*adjx*(4-adjy));
		}
		//--------------------------------------------------------- 一番下
		ex[j*w].dp_y  = df[(j-1)*pitch].dp_y *(4-adjx)*adjy *depth/128/16;	// 左端
		ex[j*w].dp_cb = df[(j-1)*pitch].dp_cb*(4-adjx)*adjy *depth/128/16;
		ex[j*w].dp_cr = df[(j-1)*pitch].dp_cr*(4-adjx)*adjy *depth/128/16;
		ex[j*w].y  = df[(j-1)*pitch].y;
		ex[j*w].cb = df[(j-1)*pitch].cb;
		ex[j*w].cr = df[(j-1)*pitch].cr;
		for(i=1;i<w-1;i++){		// 中
			// Y
			ex[j*w+i].dp_y = (df[(j-1)*pitch+i-1].dp_y * adjx * adjy
							  + df[(j-1)*pitch+i].dp_y * (4-adjx) *adjy) *depth/128/16;
			if(ex[j*w+i].dp_y)
				ex[j*w+i].y = (df[(j-1)*pitch+i-1].y*Abs(df[(j-1)*pitch+i-1].dp_y)*adjx*adjy
							   + df[(j-1)*pitch+i].y*Abs(df[(j-1)*pitch+i].dp_y)*(4-adjx)*adjy)
					/ (Abs(df[(j-1)*pitch+i-1].dp_y)*adjx*adjy +Abs(df[(j-1)*pitch+i].dp_y)*(4-adjx)*adjy);
			// Cb
			ex[j*w+i].dp_cb = (df[(j-1)*pitch+i-1].dp_cb * adjx * adjy
							   + df[(j-1)*pitch+i].dp_cb * (4-adjx) *adjy) *depth/128/16;
			if(ex[j*w+i].dp_cb)
				ex[j*w+i].cb = (df[(j-1)*pitch+i-1].cb*Abs(df[(j-1)*pitch+i-1].dp_cb)*adjx*adjy
								+ df[(j-1)*pitch+i].cb*Abs(df[(j-1)*pitch+i].dp_cb)*(4-adjx)*adjy )
					/ (Abs(df[(j-1)*pitch+i-1].dp_cb)*adjx*adjy +Abs(df[(j-1)*pitch+i].dp_cb)*(4-adjx)*adjy);
			// Cr
			ex[j*w+i].dp_cr = (df[(j-1)*pitch+i-1].dp_cr * adjx * adjy
							   + df[(j-1)*pitch+i].dp_cr * (4-adjx) *adjy) *depth/128/16;
			if(ex[j*w+i].dp_cr)
				ex[j*w+i].cr = (df[(j-1)*pitch+i-1].cr*Abs(df[(j-1)*pitch+i-1].dp_cr)*adjx*adjy
								+ df[(j-1)*pitch+i].cr*Abs(df[(j-1)*pitch+i].dp_cr)*(4-adjx)*adjy)
					/ (Abs(df[(j-1)*pitch+i-1].dp_cr)*adjx*adjy +Abs(df[(j-1)*pitch+i].dp_cr)*(4-adjx)*adjy);
		}
		ex[j*w+i].dp_y  = df[(j-1)*pitch+i-1].dp_y *adjx*adjy *depth/128/16;	// 右端
		ex[j*w+i].dp_cb = df[(j-1)*pitch+i-1].dp_cb*adjx*adjy *depth/128/16;
		ex[j*w+i].dp_cr = df[(j-1)*pitch+i-1].dp_cr*adjx*adjy *depth/128/16;
		ex[j*w+i].y  = df[(j-1)*pitch+i-1].y;
		ex[j*w+i].cb = df[(j-1)*pitch+i-1].cb;
		ex[j*w+i].cr = df[(j-1)*pitch+i-1].cr;

		logodata = dstdata;	// logodata開放, dstdataが代入されて残る
	}

	/// 色調整
	static void ColorTuning(aptr<::LOGO_PIXEL> &logodata,::LOGO_HEADER &lgh,int y,int u,int v)
	{
		::LOGO_PIXEL* lgp = logodata.get();
		for(int i=lgh.h;i;--i){
			for(int j=lgh.w;j;--j){
				lgp->y  += y * 16;
				lgp->cb += u * 16;
				lgp->cr += v * 16;
				++lgp;
			}
		}
	}	

	static int Abs(int x){ return abs(x); }
};

/*****************************************************************************/
/** The logos in use, so that filters reading the same file with the same
 *	settings share them. A logo is freed with the last filter using it.
 */
template <class COLOR>
class LogoCache {
public:
	typedef std::shared_ptr<const Logo<COLOR> > Ptr;

	/// The logo at offset pos of the file, which file_id identifies
	static Ptr Get(const std::string &file_id,HANDLE h,LONGLONG pos,
				   const ::LOGO_HEADER &lgh,const typename Logo<COLOR>::Adjust &a)
	{
		std::string key(file_id);
		key.append(reinterpret_cast<const char *>(&pos),sizeof(pos));
		key.append(reinterpret_cast<const char *>(&a),sizeof(a));

		// Held while loading: another thread may want the same logo.
		std::lock_guard<std::mutex> lock(mutex);
		std::weak_ptr<const Logo<COLOR> > &entry = logos[key];
		Ptr logo = entry.lock();
		if(!logo){
			LARGE_INTEGER li;
			li.QuadPart = pos;
			SetFilePointerEx(h,li,NULL,FILE_BEGIN);
			logo = std::make_shared<const Logo<COLOR> >(h,lgh,a);
			entry = logo;
		}
		return logo;
	}

	/// Forget the logos that have been freed
	static void Purge(void)
	{
		std::lock_guard<std::mutex> lock(mutex);
		for(auto it=logos.begin();it!=logos.end();){
			if(it->second.expired()) it = logos.erase(it);
			else ++it;
		}
	}

private:
	static inline std::mutex mutex;
	static inline std::map<std::string,std::weak_ptr<const Logo<COLOR> > > logos;
};

/*****************************************************************************/
/** 基底クラス
 */
template <class TYPE,class COLOR>
class deLOGO : public GenericVideoFilter {
protected:
	/// logos[i]: ファイル内の (first_logo+i) 番目のロゴ
	std::vector<typename LogoCache<COLOR>::Ptr> logos;
	int first_logo;
	int logocount;
	int start, fadein, fadeout, fieldi, fieldo, end;
	int logostart, logoend, loop_mode;
	const LogoKernel *simd;	///< NULL: portable code

public:
	deLOGO(const PClip &clip,const char *logofile,
				int pos_x,int pos_y,int depth,int y,int u,int v,
				int _start,int _fadein,int _fadeout,int _fieldi,int _fieldo,int _end,int _logostart,int _logoend,int _loop_mode,const char *script,
				IScriptEnvironment *env)
		: GenericVideoFilter(clip), first_logo(0), logocount(0),
		start(_start),fadein(_fadein),fadeout(_fadeout),fieldi(_fieldi),fieldo(_fieldo),end(_end),
		logostart(_logostart),logoend(_logoend),loop_mode(_loop_mode)
	{
		child->SetCacheHints(CACHE_NOTHING,0);
		simd = PickKernel(env->GetCPUFlags());

		const typename Logo<COLOR>::Adjust adjust = {pos_x,pos_y,depth,y,u,v};
		std::string error;
		try{
			ReadLogoData(logofile,adjust,script);
		}
		catch(const char *err){
			error = err;
		}
		catch(const std::exception &e){	// out of memory, or a number in script is too large
			error = e.what();
		}
		if(!error.empty()){
			env->ThrowError("%s: %s",TYPE::Name(),env->SaveString(error.c_str()));
		}
	}
	~deLOGO(){}

	PVideoFrame __stdcall GetFrame(int n,IScriptEnvironment *env);

	/// GetFrame() only reads the members, so all threads can share one instance.
	int __stdcall SetCacheHints(int cachehints,int frame_range)
	{
		return cachehints==CACHE_GET_MTMODE ? MT_NICE_FILTER : 0;
	}

protected:
	/// ロゴデータファイル読み込み
	void ReadLogoData(const char *logofile,typename Logo<COLOR>::Adjust adjust,const char *script)
	{
		class FILE_HANDLE{
			HANDLE h;
		public:
			FILE_HANDLE(void):h(INVALID_HANDLE_VALUE){}
			FILE_HANDLE(HANDLE _h):h(_h){}
			~FILE_HANDLE(){
				if(h!=INVALID_HANDLE_VALUE) CloseHandle(h);
			}
			operator HANDLE(void){ return h; }
			operator bool(void){ return h!=INVALID_HANDLE_VALUE; }
			bool operator==(HANDLE hh){ return h==hh; }
			bool operator!=(HANDLE hh){ return h!=hh; }
		};

		if(logofile==NULL){
			throw "The logofile is not specified. - ロゴデータファイルが指定されていません";
		}

		// ファイルを開く
		FILE_HANDLE hfile = CreateFile(logofile,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,
									   FILE_ATTRIBUTE_NORMAL,NULL);
		if(hfile==INVALID_HANDLE_VALUE){
			throw "The logofile is not found. - ロゴデータファイルが見つかりません";
		}
		if(GetFileSize(hfile,NULL) < sizeof(LOGO_HEADER)+LOGO_FILE_HEADER_STR_SIZE){
			throw "The logo file is irregular. -  ロゴデータファイルが不正です";
		}

		// ロゴデータ数取得
		LOGO_FILE_HEADER lfh;
		DWORD readed = 0;
		SetFilePointer(hfile,0,0,FILE_BEGIN);
		ReadFile(hfile,&lfh,sizeof(LOGO_FILE_HEADER),&readed,NULL);
		if(readed!=sizeof(LOGO_FILE_HEADER)){
			throw "Failed in reading logofile. - ロゴデータの読み込みに失敗しました";
		}
		logocount = SWAP_ENDIAN(lfh.logonum.l);
		if(logocount<=0){
			throw "The logo file is irregular. -  ロゴデータファイルが不正です";
		}

		if(logoend > -1 && logoend + 1 < logocount)
		{
			logocount = logoend + 1;
		}
		if(logostart >= logocount  )
		{
			logostart = logocount - 1;
		}
		if(logoend<0)
		{
			logoend = logocount - 1;
		}

		map<int,int> params;
		SetParams(&params,script);

		const std::string file_id = FileId(hfile,logofile);
		const int depth = adjust.depth;
		first_logo = logostart;	// SelectLogo() never goes below this
		LogoCache<COLOR>::Purge();

		LONGLONG pos = sizeof(LOGO_FILE_HEADER);
		for(int i=0;i<logocount;i++){
			::LOGO_HEADER lgh;
			LARGE_INTEGER li;
			li.QuadPart = pos;
			readed = 0;
			SetFilePointerEx(hfile,li,NULL,FILE_BEGIN);
			ReadFile(hfile,&lgh,sizeof(LOGO_HEADER),&readed,NULL);
			if(readed!=sizeof(LOGO_HEADER)){
				throw "Failed in reading logofile. - ロゴデータの読み込みに失敗しました";
			}
			if(lgh.w<=0 || lgh.h<=0){
				throw "The logo file is irregular. -  ロゴデータファイルが不正です";
			}
			pos += sizeof(LOGO_HEADER);
			if(i>=first_logo){
				map<int,int>::iterator itr = params.find(i);
				adjust.depth = itr!=params.end() ? itr->second : depth;
				logos.push_back(LogoCache<COLOR>::Get(file_id,hfile,pos,lgh,adjust));
			}
			pos += LOGO_PIXELSIZE(&lgh);
		}
	}

	/// Identifies the file and its contents; an overwritten file gets a new one
	static std::string FileId(HANDLE h,const char *logofile)
	{
		char path[4096];
		DWORD len = GetFullPathNameA(logofile,sizeof(path),path,NULL);
		std::string id = len>0 && len<sizeof(path) ? std::string(path,len) : std::string(logofile);
		id += '\0';
		BY_HANDLE_FILE_INFORMATION info;
		memset(&info,0,sizeof(info));
		GetFileInformationByHandle(h,&info);
		const DWORD v[] = {
			info.dwVolumeSerialNumber, info.nFileIndexHigh, info.nFileIndexLow,
			info.nFileSizeHigh, info.nFileSizeLow,
			info.ftLastWriteTime.dwHighDateTime, info.ftLastWriteTime.dwLowDateTime,
		};
		id.append(reinterpret_cast<const char *>(v),sizeof(v));
		return id;
	}

	int SelectLogo(int n)
	{		
		if(n< start || (end < n && end>=start)){
			return 0;
		}		

		int current,sel,range;

		current = n- start;

		switch (loop_mode)
		{
		case 0:
			sel = current+logostart;
			break;
		case 1:
			range = logoend-logostart +1;
			if(range<1)
			{
				range=1;
			}

			sel = logostart +(current%range);
			break;
				
		default:
			range = logoend-logostart;
			if(range<1)
			{
				sel=logoend;
				break;
			}


			if( (current/range)%2 ==0)
			{
				sel = logostart +(current%range);
			}else
			{
				sel = logostart +(range - (current%range));
			}


			
			break;
		}
			
		

		if(sel > logocount-1)
		{
			sel=logocount -1;
		}	

		return sel;
	}

	/// 片フィールド処理で飛ばす行か（lineは画面上の行番号）
	static bool IsSkip(int mode,int line)
	{
		switch(mode){
		case 0:
			return false;
		case 1:
			return line%2!=0;
		default:
			return line%2==0;
		}
	}

	/// フェードによる深度計算
	int CalcFade(int n)
	{
		if(n<start || (end<n && end>=start)){	// 範囲外
			return 0;
		}
		if(n < start+fadein){			// フェードイン
			return ((n - start)*2 +1)*LOGO_FADE_MAX / (fadein *2);
		}
		else if(n > end-fadeout && end>=0 && fadeout!=0){		// フェードアウト
			return ((end - n)*2 +1)*LOGO_FADE_MAX / (fadeout *2);
		}
		// 通常
		return LOGO_FADE_MAX;
	}
};

/*---------------------------------------------------------------------------*/
template <class TYPE,class COLOR>
PVideoFrame __stdcall deLOGO<TYPE,COLOR>::GetFrame(int n,IScriptEnvironment *env)
{
	PVideoFrame frame(child->GetFrame(n,env));

	int fade = CalcFade(n);
	if(fade==0) return frame;

	const Logo<COLOR> &logo = *logos[SelectLogo(n)-first_logo];
	const ::LOGO_HEADER &lgh = logo.lgh;

	// x, y, w, h of the logo and w, h of the frame are all even where COLOR
	// subsamples the chroma
	const int left   = max(int(lgh.x),0);
	const int top    = max(int(lgh.y),0);
	const int right  = min(lgh.x+lgh.w, COLOR::Width(frame));
	const int bottom = min(lgh.y+lgh.h, frame->GetHeight());
	if(left>=right || top>=bottom) return frame;	// 画面外

	env->MakeWritable(&frame);

	const int fmode = (n==start)?fieldi:(n==end)?fieldo:0;
	const bool vector = simd && logo.fits_simd[TYPE::ERASE] && fade>0 && fade<=LOGO_FADE_MAX;
	const LogoRowFunc row = TYPE::ERASE ? (vector ? simd->erase : EraseRow_C)
										: (vector ? simd->add : AddRow_C);

	for(int i=0;i<COLOR::NUM_PLANES;++i){
		const typename Logo<COLOR>::Plane &plane = logo.planes[i];
		const int id = COLOR::PlaneId(i);
		const int pitch = frame->GetPitch(id);
		// position of the logo in the frame; may be negative
		const int x0 = COLOR::ToSamples(i,lgh.x);
		const int y0 = COLOR::ToLines(i,lgh.y);
		const int x1 = COLOR::ToSamples(i,left) - x0;
		const int x2 = COLOR::ToSamples(i,right) - x0;
		const int y1 = COLOR::ToLines(i,top) - y0;
		const int y2 = COLOR::ToLines(i,bottom) - y0;

		BYTE *dst = frame->GetWritePtr(id) + (y0+y1)*pitch;
		for(int y=y1;y<y2;++y,dst+=pitch){
			if(IsSkip(fmode,y0+y)) continue;
			const int first = max(plane.rows[y].first,x1);
			const int last  = min(plane.rows[y].last,x2);
			if(first<last){
				row(dst+x0+first, plane.data+y*plane.pitch+first, last-first, fade, COLOR::Kind(i));
			}
		}
	}
	return frame;
}
