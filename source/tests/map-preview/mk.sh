set -e
P=../hm64/game/platform/3ds; R=../hm64/rt64-3ds/src/platform
g++ -O2 -Wall -Wextra -std=c++20 -I$P -I$R host2.cpp $P/diorama.cpp $P/bottom_screen.cpp $R/touch_panel.cpp -o host2
for m in ${@:-m82_0815 m87_0914}; do ./host2 $m.bin $m-; done
python3 - ${@:-m82_0815 m87_0914} <<'P'
import sys
from PIL import Image
fs=[]
for m in sys.argv[1:]: fs+=[f'{m}-{k}.ppm' for k in ('0','1','2')]
fs+=[f'{sys.argv[-1]}-{k}.ppm' for k in ('3','g1','g2','g3','g4','g5')]
W=3;o=Image.new('RGB',(W*644,(len(fs)+2)//3*412))
for i,f in enumerate(fs): o.paste(Image.open(f).resize((640,408),0),(i%W*644,i//W*412))
o.save('sheet.png')
P
