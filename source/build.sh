#!/bin/bash
# patches -> C -> 3dsx (and cia with "cia")
set -e
export DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM
cd "$(dirname "$0")/game/patches"; make CC=clang LD=ld.lld 2>&1 | grep -E 'error|warning: unres' || true
cd ..; ./N64Recomp patches.toml | tail -1
python3 - <<'P'
d=open('patches/patches.bin','rb').read(); f='RecompiledPatches/patches_bin.c'; old=open(f).read()
i=old.index('{'); j=old.index('}',i)
print(old[:i][:200].strip())
open(f,'w').write(old[:i]+'{'+','.join(map(str,d))+old[j:])
P
grep -n 'patches_bin_size' RecompiledPatches/patches_bin.c | cut -c1-120; stat -c%s patches/patches.bin
cmake --build build-3ds 2>&1 | grep -E ' error|3dsxtool' || true
if [ "$1" = cia ]; then cmake --build build-3ds --target HarvestMoon64_3DS_cia 2>&1 | tail -1; fi
