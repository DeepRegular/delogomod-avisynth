/** @file
 *	@brief Per-row logo arithmetic: portable reference code and an AVX2 version.
 *
 *	Both give the same bytes for every input. This file is part of DeLOGO and
 *	is distributed under the GNU General Public License, version 2 or later.
 */
#ifndef ___KERNEL_H
#define ___KERNEL_H

/// Opacity and colour of one sample, as stored by COLOR::LOGO_PIXEL
struct LogoSample {
	short dp, c;
};

/// Which conversion each byte of a row needs
enum SampleKind {
	SAMPLE_Y,		///< all luma
	SAMPLE_C,		///< all chroma
	SAMPLE_YUY2,	///< Y U Y V ... ; rows must start on a multiple of 4 bytes
};

/// Processes n bytes at dst. fade is what CalcFade() returns.
typedef void (*LogoRowFunc)(unsigned char *dst, const LogoSample *lgp, int n, int fade, SampleKind kind);

void EraseRow_C(unsigned char *dst, const LogoSample *lgp, int n, int fade, SampleKind kind);
void AddRow_C(unsigned char *dst, const LogoSample *lgp, int n, int fade, SampleKind kind);

/// The AVX2 rows divide in single precision, which truncates like an integer
/// division only while the numerator fits in 24 bits. Use them for a sample
/// only if this holds, and only with 0 <= fade <= LOGO_FADE_MAX.
bool FitsAVX2(bool erase, const LogoSample &s);
void EraseRow_AVX2(unsigned char *dst, const LogoSample *lgp, int n, int fade, SampleKind kind);
void AddRow_AVX2(unsigned char *dst, const LogoSample *lgp, int n, int fade, SampleKind kind);

#endif
