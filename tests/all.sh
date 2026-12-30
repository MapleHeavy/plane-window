#!/usr/bin/env bash
# Everything a push has to pass. Cloudflare runs it before the site goes live (see wrangler.jsonc), and a failure stops the deploy.
# "bash tests/all.sh c" also checks the drawing code, which needs a C compiler.
set -e; cd "$(dirname "$0")/.."
for t in book fun live; do node tests/$t.test.js; done
node tests/worker.test.mjs
[ "$1" = c ] || exit 0
O=$(mktemp -d); trap 'rm -rf "$O"' EXIT
for t in type fav paint window draw; do ${CC:-cc} -O2 -w -Wno-trigraphs -Ifirmware/PlaneWindow tests/$t.test.c -lm -lpthread -o "$O/$t"; "$O/$t"; done
