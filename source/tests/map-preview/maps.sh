P=../hm64/game/platform/3ds; R=../hm64/rt64-3ds/src/platform
g++ -O2 -Wall -Wextra -std=c++20 -I$P -I$R host2.cpp $P/diorama.cpp $P/bottom_screen.cpp $R/touch_panel.cpp -o host2 2>&1 | grep -v unused.param | grep error
ls all/*.bin | xargs -P4 -I{} sh -c 'n=$(basename {} .bin); ./host2 {} all/$n- >/dev/null'
python3 -c "
import glob
from PIL import Image
fs=sorted(glob.glob('all/d*-0.ppm'))[1:]
for k in range(2):
    o=Image.new('RGB',(6*324,4*208))
    for i,f in enumerate(fs[k*24:k*24+24]): o.paste(Image.open(f),(i%6*324,i//6*208))
    o.save(f'maps{k}.png')
"
