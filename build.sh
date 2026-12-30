#!/bin/sh
# Wymaga clang + wasm-ld + python3 (NixOS: nix-shell -p llvmPackages.clang-unwrapped lld python3)
set -e
# -fno-builtin-strlen, -wcslen: clang >= 21 rozpoznaje w core.c pętle liczące długość napisu i wstawia
# wywołania, których w budowie -nostdlib nikt nie dostarcza (wasm-ld: undefined symbol). Starszy clang tego nie pokaże,
# więc przed wydaniem buduj w powłoce z shell.nix, tej samej, której używa GitHub.
# Bez -ffast-math: kompilator mógłby przestawiać działania i to samo ziarno dawałoby inną jaskinię po zmianie jego wersji.
clang --target=wasm32 -O2 -msimd128 -mbulk-memory -nostdlib -fno-builtin-strlen -fno-builtin-wcslen -Wall -Wno-dangling-else -DVERSION="\"$(cat VERSION)\"" $CFLAGS \
  -Wl,--no-entry -Wl,--strip-all -Wl,-z,stack-size=65536 -o core.wasm core.c
# instrukcja rysuje obrazy sama, tym samym silnikiem; żeby ustawić scenę, potrzebuje funkcji testowych
man=$(mktemp); trap 'rm -f "$man"' EXIT
clang --target=wasm32 -O2 -msimd128 -mbulk-memory -nostdlib -fno-builtin-strlen -fno-builtin-wcslen -Wall -Wno-dangling-else -DVERSION="\"$(cat VERSION)\"" -DTEST \
  -Wl,--no-entry -Wl,--strip-all -Wl,-z,stack-size=65536 -o "$man" core.c
python3 - "${OUT:-index.html}" "$man" <<'P'
import base64,gzip,os,re,sys
b=lambda f:base64.b64encode(open(f,'rb').read()).decode()
h=open('page.html',encoding='utf-8').read().replace('@@WASM@@',b('core.wasm')).replace('@@FONT@@',b('iosevka.woff2'))
open(sys.argv[1],'w',encoding='utf-8').write(h); print(sys.argv[1],len(h),'B')
# instrukcja: obok gry, z tą samą czcionką; liczby bierze wprost ze stałych w core.c
D=dict(re.findall(r'^#define (\w+)\s+([^/\n]+?)\s*(?://.*)?$',open('core.c',encoding='utf-8').read(),re.M))
def num(n): v=D[n]; v=re.sub(r'[A-Z]\w+',lambda m:num(m[0]),v); return '%g'%eval(v.replace('f',''))
m=open('manual/page.html',encoding='utf-8').read().replace('@@FONT@@',b('iosevka.woff2'))
m=m.replace('@@WASM@@',base64.b64encode(gzip.compress(open(sys.argv[2],'rb').read(),9,mtime=0)).decode())
p=open('page.html',encoding='utf-8').read()
for k in ('SCHEMATY','ZNAKI'): m=m.replace('@@'+k+'@@',re.search('// <<'+k.lower()+r'.*?\n(.*?)// >>',p,re.S)[1])
m=m.replace('@@VERSION@@',open('VERSION').read().strip())
m=re.sub(r'@@([A-Z_]+)@@',lambda k:num(k[1]),m)
o=os.path.join(os.path.dirname(sys.argv[1]),'instrukcja.html'); open(o,'w',encoding='utf-8').write(m); print(o,len(m),'B')
P
