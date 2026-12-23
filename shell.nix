# kaganek — every tool the Makefile, the scripts, or the tests invoke, and
# nothing else.
#
# Deliberate absences:
#   - docker: provided by the host (this project runs inside the container).
#   - git: provided by the host; used by people, not invoked by the Makefile.
{ pkgs ? (import <nixpkgs> {})}:
pkgs.mkShell {
  buildInputs = with pkgs; [
    # Makefile-invoked: emcc (build), node (test), python3 (run: static server)
    emscripten
    nodejs
    python3
  ];
}
