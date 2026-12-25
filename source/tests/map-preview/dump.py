import struct,glob,hashlib,sys
seen={}
for f in sorted(glob.glob('sdmc/3ds/HarvestMoon64/states/*.state')):
    d=open(f,'rb').read()
    h=struct.unpack_from('<8sII32s10I',d,0)
    mem=h[6];pages=h[13];P=4096
    n=mem//P; bl=(n+7)//8
    end=len(d)-8-pages*P
    bm=d[end-bl:end]
    if sum(bin(x).count('1') for x in bm)!=pages: print('bad',f,mem,pages);continue
    r=bytearray(mem);p=end
    for i in range(n):
        if bm[i//8]>>(i&7)&1: r[i*P:i*P+P]=d[p:p+P];p+=P
    b=lambda a:r[(a&0x7fffff)^3]
    fl=lambda a:struct.unpack_from('<f',r,a&0x7fffff)[0]
    key=(b(0x80170458),b(0x801FB5CA),b(0x8017027F))
    if key in seen: continue
    seen[key]=1
    o='m%02d_%02d%02d.bin'%key
    open(o,'wb').write(r[:0x800000])
    print(o,f.split('/')[4],'map',b(0x80170458),b(0x80205635),'day',b(0x80158260),'pos',[round(fl(0x80189060+0x48+4*i)) for i in range(3)],'rot',[fl(0x8017044C+4*i) for i in range(3)])
