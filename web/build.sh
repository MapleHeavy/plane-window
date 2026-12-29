#!/usr/bin/env bash
# Rebuilds the front page, the demo and the phone app from source, into ../public.
# Needs Python 3 and: pip install ziglang pillow
set -e; cd "$(dirname "$0")"; F=../firmware/PlaneWindow; P=../public
python3 planes.py; mv pw_fleet.h $F/          # aircraft shapes and airline paint
python3 mkfont.py; mv pw_font.h $F/           # the screen's lettering
python3 mkfont.py 3                           # the phone's finer lettering (3 MB, so it isn't kept in the project)
Z="python3 -m ziglang cc -target wasm32-wasi -mexec-model=reactor -Wl,--export-dynamic -Wl,-s -Wno-trigraphs -I$F -I."
$Z -O2 -o $P/planewindow.wasm demo.c $F/planewindow.c -lm
$Z -O3 -DPW_K=3 -DPW_TALL=48 -o $P/live/planewindow3.wasm live.c $F/planewindow.c -lm
$Z -O3 -DPW_K=3 -DPW_TALL=0 -o $P/live/planewindow3-short.wasm live.c $F/planewindow.c -lm      # closed iPhone Duo
$Z -O3 -DPW_K=3 -DPW_TALL=145 -o $P/live/planewindow3-tall.wasm live.c $F/planewindow.c -lm     # big open screens
python3 mkpage.py page.html book.js fun.js logedit.js $F/page.h                                          # the screen's settings page
cp live.js book.js fun.js logedit.js $P/live/; cp live.html $P/live/index.html; python3 make_site.py
