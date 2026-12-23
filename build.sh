#!/bin/sh
# Wymaga clang + wasm-ld + python3 (NixOS: nix-shell -p llvmPackages.clang-unwrapped lld python3)
set -e
# -fno-builtin-wcslen: clang >= 21 rozpoznaje jedną z pętli w core.c jako wcslen i wstawia
# wywołanie, którego w budowie -nostdlib nikt nie dostarcza (wasm-ld: undefined symbol).
clang --target=wasm32 -O3 -ffast-math -msimd128 -mbulk-memory -nostdlib -fno-builtin-wcslen -Wall -Wno-dangling-else $CFLAGS \
  -Wl,--no-entry -Wl,--strip-all -Wl,-z,stack-size=65536 -o core.wasm core.c
python3 - "${OUT:-index.html}" <<'P'
import base64,sys
b=lambda f:base64.b64encode(open(f,'rb').read()).decode()
h=open('page.html',encoding='utf-8').read().replace('@@WASM@@',b('core.wasm')).replace('@@FONT@@',b('iosevka.woff2'))
open(sys.argv[1],'w',encoding='utf-8').write(h); print(sys.argv[1],len(h),'B')
P
