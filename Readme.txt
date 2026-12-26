ldpファイル内のロゴを上から順番に1フレームずつ使用する透過性ロゴフィルタ ver0007

-----------------------------------------------------------------------------------------------------------------
開発環境
VisualStudio Professional 2012

必要動作環境
Avisynth2.5.8[YV12/YUY2]　(32bit)
Visual C++ 2012 再頒布可能パッケージ 
-----------------------------------------------------------------------------------------------------------------
EraseLogomod(clip,(string)logofile,
		(int)pos_x,(int)pos_y,
		(int)depth,(int)yc_y,(int)yc_u,(int)yc_v,
		(int)start,(int)fadein,(int)fadeout,(int)fieldin,(int)fieldout,(int)end,
		(int)logo_start,(int)logo_end,
		(int)loop,
		(bool)interlaced
		(string)script)

AddLogomod(clip,(string)logofile,
		(int)pos_x,(int)pos_y,
		(int)depth,(int)yc_y,(int)yc_u,(int)yc_v,
		(int)start,(int)fadein,(int)fadeout,(int)fieldin,(int)fieldout,(int)end,
		(int)logo_start,(int)logo_end,
		(int)loop,
		(bool)interlaced
		(string)script)

ldpファイル内にあるロゴデータを上から順番に1フレームずつ使用します。

-----------------------------------------------------------------------------------------------------------------
【通常版からの変更点】

・以下のオプションは削除

	[logoname]

・代わって以下のオプションを追加

	[fieldin] 	開始フレームのみ片フィールド処理を行います(default:0)
	[fieldout]	終了フレームのみ片フィールド処理を行います(default:0)
			0=通常
			1=偶数フィールドのみロゴ処理を行います
			2=奇数フィールドのみロゴ処理を行います


	[logo_start]	ldpファイル内の最初に使うロゴデータの番号(default:0)
	[logo_end]	ldpファイル内の最後に使うロゴデータの番号(default:-1)


	[loop]		ロゴ番号をループします(default:0)

			0:	ループしません
			1:	0123→0123→0123→0123…の順でロゴ番号をループします。
			2:	012→321→012→321…の順でロゴ番号をループします。


	[script] 	ロゴ番号を個別に指定してdepthの値を変更できます。
		 	指定方法はexample.avs参照

・デフォルト値の変更

	[interlaced]	(default:true)

	その他オプションのデフォルト値は通常版と同じ


-----------------------------------------------------------------------------------------------------------------
オリジナル
配布サイト／http://vm104.xen.klab.org/mksoft/(現在は消滅)
作者／MakKi氏

-----------------------------------------------------------------------------------------------------------------
Copyright (C) 2014 putin
http://putin999.blog.fc2.com/
http://putin999.web.fc2.com/
http://putin999.bbs.fc2.com/
https://twitter.com/putin_999/
http://himast.in/user/16463