# kaganek — JavaScript + WebAssembly web app.

WASM_DIR := build/wasm
PUBLIC_WASM := public/wasm
PORT := 5173

# without this, a bare `make` would run the first target (build)
.DEFAULT_GOAL := help

.PHONY: help build test run check clean

help:
	@echo "kaganek — make targets:"
	@echo ""
	@echo "  help   this list"
	@echo "  build  compile src/core/add.c to build/wasm/, copy to public/wasm/"
	@echo "  test   build, then run the node test suite (node --test)"
	@echo "  run    build, then serve public/ on http://localhost:$(PORT)"
	@echo "  check  the gate: build + test"
	@echo "  clean  remove build/ and public/wasm/"

build:
	@mkdir -p $(WASM_DIR)
	emcc src/core/add.c -O2 -o $(WASM_DIR)/add.js \
		-sMODULARIZE=1 -sEXPORTED_FUNCTIONS='["_add"]' \
		-sEXPORTED_RUNTIME_METHODS='["ccall","cwrap"]'
	@mkdir -p $(PUBLIC_WASM)
	@cp $(WASM_DIR)/add.js $(WASM_DIR)/add.wasm $(PUBLIC_WASM)/

test: build
	# a directory argument is not expanded by this node; a glob is
	node --test test/*.test.js

check: build test

run: build
	python3 -m http.server $(PORT) --directory public

clean:
	rm -rf build $(PUBLIC_WASM)
