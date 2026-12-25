# frames whose dark-pixel count jumps against their neighbours: glitch.py dir from to
import sys,glob
import numpy as np
from PIL import Image
fs=[f for f in sorted(glob.glob(sys.argv[1]+'/f0*.ppm')) if int(sys.argv[2])<=int(f[-10:-4])<=int(sys.argv[3])]
v=np.array([(np.asarray(Image.open(f))[:240].astype(int).sum(2)<100).sum() for f in fs])
bad=[(int(fs[i][-10:-4]),int(v[i]-np.median(v[max(0,i-9):i+10]))) for i in range(len(v)) if v[i]-np.median(v[max(0,i-9):i+10])>150]
print(sys.argv[1],len(fs),'frames, bad',len(bad),bad[:10])
