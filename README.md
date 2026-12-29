# delogomod for AviSynth+（SIMD / マルチスレッド対応版）

[English](#english)

動く透過性ロゴを消す（または付ける）AviSynth プラグイン delogomod を、64bit の AviSynth+ 向けに速くしたものです。.ldp ファイルに入っているロゴを、上から順に 1 フレームずつ使います。
元の DeLOGO は MakKi 氏、改変版の delogomod は putin 氏の作です。このリポジトリは、どちらの方による版でもありません。元にしたのは 0009 で、配布ページは[putin 氏のブログ記事](http://putin999.blog.fc2.com/blog-entry-72.html)（[アーカイブ](https://web.archive.org/web/20240211013408/http://putin999.blog.fc2.com/blog-entry-72.html)）です。

動かないロゴには [delogo-avisynth](https://github.com/DeepRegular/delogo-avisynth) を使ってください。

## 使い方

[Releases](https://github.com/DeepRegular/delogomod-avisynth/releases) の zip を展開し、`x64/delogomod.dll` を AviSynth+ の `plugins64+` に入れます。
関数と引数は元の delogomod と同じです。

```
EraseLogomod(clip, logofile, pos_x, pos_y, depth, yc_y, yc_u, yc_v,
             start, fadein, fadeout, fieldin, fieldout, end,
             logo_start, logo_end, loop, interlaced, script)
AddLogomod(（引数は EraseLogomod と同じ）)
```

引数の説明は `Readme.txt`、使用例は `example.avs` にあります（どちらも元の配布物のまま、文字コードは Shift_JIS）。
対応する色空間は YV12 と YUY2 です。

## 元の版からの変更点

- ロゴの計算を SSE4.1・AVX・AVX2 にしました。使う命令は CPU に合わせて自動で選びます。
- AviSynth+ のマルチスレッド（MT_NICE_FILTER）に対応しました。
- 同じファイルを同じ設定で使う行は、何行あってもロゴデータを共有します。`logo_start` より前のロゴは読みません。
- ロゴデータのファイルを、ほかのソフトが読んでいる間も開けるようにしました。
- YUY2 で、画面の右端をはみ出すロゴを使うと範囲外に書き込む不具合を直しました。
- YV12 で、画面の上端をはみ出すロゴの色差がずれる不具合を直しました。

ロゴが画面内に収まっていれば、出力は元の x64 DLL と 1 バイトも変わりません。

SSE4.1 もない CPU では、従来と同じ計算に切り替わります。どの処理でも結果は同じです。

## 速さとメモリ

1920x1080 の YV12 で、ロゴが 106 枚入った 150MB の .ldp を使ったときの値です。

| | 元の x64 DLL | この版 |
|---|---|---|
| 1 フレームの処理 | 0.88 ms | 0.23 ms |
| 10 行並べたときの読み込み | 1.6 秒 | 0.3 秒 |
| 同、最大メモリ | 786 MB | 123 MB |
| 10 行と `Prefetch(4)` での読み込み | 6.7 秒 | 0.3 秒 |
| 同、最大メモリ | 3.1 GB | 176 MB |

エンコードの時間に比べると処理時間はどちらもわずかなので、全体の時間はほとんど変わりません。1 行だけで使うときは、読み込みが元より 0.05 秒ほど長くなります。

動作は Wine 上の AviSynth+ 3.7.6 で確認しました。実機の Windows では未確認です。

## ビルド

Linux で `./build-linux-cross.sh` を実行すると、`bin/x64/delogomod.dll` ができます。
clang と、cargo-xwin が取得した MSVC SDK が必要です。
AviSynth の C++ インターフェースは MSVC の ABI が前提なので、MinGW ではビルドできません。

ライセンスは GPL v2 以降です（`COPYING.txt`）。

## English

delogomod, the AviSynth plugin that removes (or adds) animated translucent logos, made faster for 64-bit AviSynth+. It uses the logos stored in a .ldp file from top to bottom, one per frame.
The original DeLOGO is by MakKi and the modified delogomod by putin. This is not a release by either of them. It is based on version 0009, published in [putin's blog post](http://putin999.blog.fc2.com/blog-entry-72.html) ([archived copy](https://web.archive.org/web/20240211013408/http://putin999.blog.fc2.com/blog-entry-72.html)). For logos that do not move, use [delogo-avisynth](https://github.com/DeepRegular/delogo-avisynth).

Unpack the zip from [Releases](https://github.com/DeepRegular/delogomod-avisynth/releases) and put `x64/delogomod.dll` in `plugins64+`. The functions and arguments are the same as in the original (see above). YV12 and YUY2 are supported.

- The logo arithmetic uses SSE4.1, AVX or AVX2, whichever the CPU has. CPUs with none of them run the original arithmetic. The results are always the same.
- Multithreading is supported (MT_NICE_FILTER).
- Calls that use the same file with the same settings share the logo data. Logos before `logo_start` are not loaded.
- The logo file can be opened while other programs are reading it.
- YUY2: a logo reaching past the right edge of the frame no longer writes out of bounds.
- YV12: a logo reaching past the top edge no longer gets misplaced chroma.

As long as the logo lies inside the frame, the output is byte-identical to the original x64 DLL.

With a 150 MB .ldp used by ten calls and `Prefetch(4)`, peak memory drops from 3.1 GB to 176 MB and loading from 6.7 to 0.3 seconds. Encoding takes far longer than either version of this filter, so expect little change in total time. Tested with AviSynth+ 3.7.6 under Wine, not yet on a real Windows machine.

To build it on Linux, run `./build-linux-cross.sh` (needs clang and the MSVC SDK that cargo-xwin downloads).

License: GPL v2 or later (`COPYING.txt`).
