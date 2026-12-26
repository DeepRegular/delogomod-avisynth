
#------ 某BS局の動く赤いロゴを消すためのスクリプト -----#
function EraseAnip(clip c,string file,int "start",int "logo_start")
{
  start = default(start,0)
  logo_start = default(logo_start,0)
  return c.EraseLogomod(logofile=file,start=start,end=start+218,fadeout=28,logo_start=logo_start)
}



#------ ロゴ番号ごとのdepthの値を個別に指定する -----#

#下記の例ではロゴ番号0～7のdepthを個別に指定しています。それ以外のロゴは引数のdepthで指定した値が使用されます。
list="""
[0]180
[1]156
[2]150
[3]144
[4]144
[5]140
[6]136
[7]136
"""
EraseLogomod(logofile=file,depth=128,start=start,end=start+218,fadeout=28,logo_start=logo_start ,script=list)

