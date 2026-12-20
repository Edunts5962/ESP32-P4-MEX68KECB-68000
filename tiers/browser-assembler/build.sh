#!/usr/bin/env sh
set -eu
zig cc -target wasm32-wasi -Oz -Wl,--strip-all -o assembler.wasm \
    clown/frontend-custom.c clown/dictionary.c clown/io.c clown/lexical.c \
    clown/options.c clown/semantic.c clown/shared-memory.c clown/strcmpci.c \
    clown/string.c clown/string-stack.c clown/substitute.c clown/syntactic.c
npm ci --no-audit --no-fund
npx esbuild assembler.mjs --bundle --format=esm --target=es2020 --outfile=assembler.js
