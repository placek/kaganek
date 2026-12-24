#!/bin/sh
set -e
CFLAGS=-DTEST OUT=/tmp/kaganek-test.html ./build.sh
MANUAL=/tmp/instrukcja.html node manual-test.mjs
node gen-test.mjs
node walk-test.mjs
TOUCH=1 node walk-test.mjs
node touch-test.mjs
node return-test.mjs
node bag-test.mjs
node risk-test.mjs
node light-test.mjs
node extras-test.mjs
node story-test.mjs
./build.sh   # wraca do wersji bez funkcji testowych
