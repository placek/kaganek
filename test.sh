#!/bin/sh
# Jedna budowa z -DTEST, potem wszystkie testy naraz: niczego nie dzielą poza gotowym plikiem. Wynik każdego pokazuje się w całości.
set -e
CFLAGS=-DTEST OUT=/tmp/kaganek-test.html ./build.sh
log=$(mktemp -d); trap 'rm -rf "$log"' EXIT
run(){ name=$1; shift; { if "$@" >"$log/$name.out" 2>&1; then echo ok; else echo BŁĄD; fi >"$log/$name.res"; } & }
export MANUAL=/tmp/instrukcja.html
for p in 0 1; do run walk-$p env PART=$p/2 node walk-test.mjs; run walk-touch-$p env PART=$p/2 TOUCH=1 node walk-test.mjs; done
for p in 0 1 2 3; do run return-$p env PART=$p/4 node return-test.mjs; done
for p in 0 1; do run save-$p env PART=$p/2 node save-test.mjs; done
for p in 7 23; do run touch-$p env SEED=$p node touch-test.mjs; done
for t in font manual gen bag risk edge trait light mood sketch extras story proof ui robust teren; do run $t node $t-test.mjs; done
wait
bad=0
for r in "$log"/*.res; do n=$(basename "$r" .res); echo "── $n: $(cat "$r")"; cat "$log/$n.out"; [ "$(cat "$r")" = ok ] || bad=1; done
./build.sh   # wraca do wersji bez funkcji testowych
exit $bad
