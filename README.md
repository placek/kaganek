# kaganek

A simple web app: JavaScript on top of a WebAssembly core. The core is C
compiled to `.wasm` with emscripten; the page in `public/` calls it through
the generated JS glue.

## Stack

- `node` + `node --test` — JavaScript side and tests
- `emscripten` (`emcc`) — C → WebAssembly build
- `python3 -m http.server` — local static server

## Quick start

```sh
direnv allow
make          # list the targets
make check    # build the wasm core + run the test suite
make run      # serve on http://localhost:5173
```

## Layout

```
shell.nix      every tool the Makefile invokes
.envrc         enters the Nix shell (use nix)
Makefile       every way of using the project
src/core/      the C core, compiled to WebAssembly
public/        the web app (index.html, app.js, wasm/ build copy)
test/          the node test suite
```

No secrets yet: there is no `.env`. When the app needs machine-local values,
add `.env.example`, copy it to `.env` (gitignored) and load it from `.envrc`.
