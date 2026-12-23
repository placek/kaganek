# kaganek — every tool build.sh, test.sh, the Makefile or the tests invoke, and
# nothing else. The GitHub Pages workflow enters this same shell, so the page is
# built with the toolchain described here.
#
# Deliberate absences:
#   - git: provided by the host; used by people, not invoked by the Makefile.
{ pkgs ? (import <nixpkgs> {})}:
pkgs.mkShell {
  buildInputs = with pkgs; [
    # build.sh: clang --target=wasm32 (clang-unwrapped, no host glibc wrapper)
    llvmPackages.clang-unwrapped
    # build.sh: wasm-ld, invoked by clang as the wasm32 linker
    lld
    # build.sh: inlines core.wasm + iosevka.woff2 into page.html; also `make run`
    python3
    # test.sh: the *-test.mjs suite
    nodejs
  ];
}
