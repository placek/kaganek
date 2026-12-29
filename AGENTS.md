# kaganek

Commands an agent must know:

- `make check` — the gate: builds with `-DTEST`, then runs every `*-test.mjs`
  in parallel (~2 min on 4 cores: the walk and return tests play out whole caves, move by move)
- `make run` — build the published page, then serve it on http://localhost:5173

Everything else is a make target; `make help` lists them with descriptions.
The shell comes from `shell.nix` via `.envrc` (`use nix`).

The page to edit is `page.html`: `build.sh` pastes the compiled wasm and the
font into it and writes `index.html`. The player manual is `manual/page.html`,
built the same way into `instrukcja.html`; its numbers come from the `#define`s
in `core.c`, its pictures and colours from the engine itself (`SCENES` in that file), but its prose is by hand: update it when a rule of play changes. `core.c` is a single translation unit —
it includes `gen.c`, `teren.c`, `story.c`, `trophy.c`, `news.c`, `touch.c` and `save.c`.

`VERSION` is the number the game shows: raise it in every change that gets published,
and add an entry on top of `NEWS` in `news.c`: what the player will notice (`ui-test.mjs` checks that it is there).
A new variable that changes during play belongs in `PART` or `GRID` in `save.c`,
or saved games will lose it (`save-test.mjs` compares a loaded game move by move).

A push to `main` publishes the page: `.github/workflows/pages.yml` rebuilds it
from source behind `make check` and deploys it to GitHub Pages.

`README.md` carries the rest: what each file holds, what the generator
guarantees, which constants tune the cave.

<!-- graft:start -->
## Graft — repo context graph

This repo is indexed in `graft/`: small linked markdown nodes that explain each
system and carry exact file:line spans, kept in sync with the code through git.

For ANY task here — understanding how something works, finding where code lives,
or scoping a change — get context from the graph before grepping or opening
source files. Re-ask freely (it's cheap) and reuse literal identifiers you
already have (symbol, error string, file name) as the query. New to this repo?
Run `graft map` first — a token-budgeted orientation (dir clusters, hubs,
hotspots), no LLM, no key.

- Run `graft ask "<your question>" --source` → ranked nodes with the relevant
  code spans inlined (each hit's ≤8-line crux by default; `--full` for whole
  definitions when the crux isn't enough). Match the tool to the task shape:
  for understanding or editing, the top node IS the answer — cite its
  `covers:` file:line spans and edit straight from `--source`. For
  exhaustive tasks ("every occurrence / every caller of this pattern"), ranked
  results are top-N, not complete — run `graft grep "<literal>"` instead
  (exhaustive over indexed files, grouped by enclosing symbol), falling back
  to raw `grep -rn` only for unindexed files.
- `graft skeleton <file>` → every definition's signature + span, ~10× cheaper
  than reading the file; use it to skim an API surface.
- `graft callers <symbol>` gives precomputed, exact edges — who calls this.
  Add `--direction out` for what it calls, or `--depth N` to walk
  transitively for the full blast radius. For structural questions, skip
  ranking and use this directly.
- Or browse: `graft/INDEX.md` lists every node; follow the links.
- Monorepos and folders of multiple repos rank fairly across sub-projects —
  hits carry `[scope/]` labels naming which one they're from. Narrow with
  `graft ask "<task>" --in <scope>/` once you know where you're working.

If a returned span is truncated ("+N more lines"), open the file at that exact
range before finalizing. Only open source files when a node genuinely lacks a
needed detail, and then at the exact file:line the node points to — never
re-read whole files.

After big code changes, refresh the graph with `graft build` (deterministic,
no API key, $0).
<!-- graft:end -->
