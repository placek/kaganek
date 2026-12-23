# kaganek

Commands an agent must know:

- `make check` — the gate: build the wasm core and run the test suite
- `make run` — build, then serve the app on http://localhost:5173

Everything else is a make target; `make help` lists them with descriptions.
The shell comes from `shell.nix` via `.envrc` (`use nix`).
