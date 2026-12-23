# kaganek — an ASCII cave in C → WebAssembly, published as a single HTML file.

PORT := 5173
SITE := dist

# without this, a bare `make` would run the first target (build)
.DEFAULT_GOAL := help

.PHONY: help build test check site run clean

help:
	@echo "kaganek — make targets:"
	@echo ""
	@echo "  help   this list"
	@echo "  build  compile core.c to core.wasm, inline it + the font into index.html"
	@echo "  test   the full suite (test.sh): builds with -DTEST, runs every *-test.mjs"
	@echo "  check  the gate: the same as test (test.sh builds before and after)"
	@echo "  site   build the published page into $(SITE)/index.html"
	@echo "  run    build the site, then serve it on http://localhost:$(PORT)"
	@echo "  clean  remove core.wasm, test.html and $(SITE)/"

build:
	./build.sh

test:
	./test.sh

check: test

# what GitHub Pages publishes: one directory, one self-contained file
site:
	@mkdir -p $(SITE)
	OUT=$(SITE)/index.html ./build.sh

run: site
	python3 -m http.server $(PORT) --directory $(SITE)

clean:
	rm -f core.wasm test.html
	rm -rf $(SITE)
