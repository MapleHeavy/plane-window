# Plane Window

An airplane window for your desk. It finds the real planes flying over you, paints them in 3D and flips up where they're headed, like the old airport boards.

**[Try it in your browser](https://planewindow.app)** or **[use it on your phone](https://planewindow.app/live/)**

![Four Plane Window screens: a plane over a flip board, the logbook, a map of flights, and Santa's sleigh in front of the moon](docs/windows.webp)

(The flights in the pictures are made up. The planes in the sky aren't.)

## What it does

- Shows the closest plane overhead with its route, height, speed and which way to look
- Knows the usual planes around Toronto, plus a few famous ones
- Keeps a pilot-style logbook of your flights, every plane it's seen, and a life list of types
- Maps your flights and counts airports, airlines and laps around the Earth
- Counts down to your next flight, follows it live, and writes it in the logbook when it lands
- Tracks someone else's flight and says about when they'll land
- Keeps tabs on your favourite plane wherever it is, and speaks up when it takes off, lands or flies over you
- Airport weather, emergency codes, the real moon, lightning, and Santa on Christmas Eve

## Three ways to run it

| | What | Where |
|---|---|---|
| **The screen** | A Guition JC4827W543C (4.3 inch ESP32-S3 touch screen) in a 3D-printed case | [Print, install and set up](https://planewindow.app) |
| **Your phone** | A web app you add to your Home Screen | [planewindow.app/live](https://planewindow.app/live/) |
| **The demo** | The same drawing code, with sample planes | [planewindow.app](https://planewindow.app) |

Fair warning: only one of these has been built so far. It runs on a real screen in the printed case, but you'd be an early one, so expect a rough edge or two.

## What's in here

One C file, `planewindow.c`, draws everything on all three. The rest is plumbing.

```
firmware/PlaneWindow   the program for the screen (Arduino, ESP32-S3)
  main.cpp             screen, touch, boards, sleep
  planewindow.c        draws everything: sky, 3D plane, split-flap board
  pw_fleet.h           aircraft shapes and airline paint (made by web/planes.py)
  pw_geo.h             airports, coastlines and lakes for the map (made by web/mkgeo.py)
  net.h                flight data, routes, weather, airport reports, emergencies
  store.h              the logbook: your flights, planes spotted, life list
  web.h, page.h        the settings page (page.h is made by web/mkpage.py)
  sim.h, simrun.h      checks for Espressif's emulator, left out of the normal build
web                    the demo and the phone app
  fun.js               your year, spotter bingo and boarding passes
  book.js, logedit.js  your flights: matching, merging, CSV, backups and the editor
  demo.*               the browser demo
  live.*               the phone app
  make_site.py         the front page
  build.sh             rebuilds all of the above into public
case                   scripts for the case, the window styles and the metal body
tests                  checks for the logbook, the pass-through, the paint, the plane types, the window shape, your favourite plane and drawing on two cores
public                 the website, ready to serve, with the print files and built firmware
worker/index.js        passes the phone app's questions to the flight and weather services
wrangler.jsonc         Cloudflare settings
build.sh               compiles the firmware with arduino-cli
```

## Building it

**Firmware:** run `bash build.sh`. It needs [arduino-cli](https://arduino.github.io/arduino-cli/) and fetches the rest: esp32 core 3.3.7, ArduinoJson 7.3.0, WiFiManager 2.0.17, bb_spi_lcd 2.7.1 and bb_captouch 1.3.2.

**Website, demo and phone app:** `pip install ziglang pillow`, then `bash web/build.sh`. It takes a few seconds and rebuilds everything in `public`. `npx wrangler dev` runs the site on your computer. To host your own copy, change the address in `wrangler.jsonc` first.

**Case:** the STL and STEP files are in `public/print`, ready to use. `case/windows.py` makes the cabin, slim, bolted, retro and exit row windows, and a new style only needs a new outline. `case/case_v2.py` makes the body, fit test, back cover and stand, `case/classic_v2.py` makes the classic window, `case/compact.py` makes the smaller case, and `case/metal_body.py` makes the metal body in both sizes.

**Tests:** `node tests/book.test.js` and `node --experimental-default-type=module tests/worker.test.mjs`. Wrong plane types and your favourite plane: the same line as the window shape, with `tests/type.test.c` or `tests/fav.test.c`. Drawing on two cores: the same line again, with `tests/draw.test.c` and `-lpthread`. The window shape: `python3 -m ziglang cc -Wno-trigraphs -Ifirmware/PlaneWindow tests/window.test.c -lm -o window && ./window`.

## Your data

Your logbook stays on your phone or your screen. There's no account. The flight services get your location rounded to about a kilometre, and the website doesn't log it.

## Where the data comes from

Planes from [adsb.fi](https://adsb.fi) (the screen) and [adsb.lol](https://adsb.lol) (the phone app, and the screen's backup), routes from [adsbdb](https://www.adsbdb.com), weather from [Open-Meteo](https://open-meteo.com) and [aviationweather.gov](https://aviationweather.gov), first location guess from [ipwho.is](https://ipwho.is). They're free for personal use only. The map uses OurAirports and Natural Earth, both public domain.

## Take it

It's all open source under the [MIT licence](LICENSE). Use it, change it, print it, share it. The finished firmware file is GPL 3.0, because the screen driver inside it is. [THIRD-PARTY.md](THIRD-PARTY.md) has the details.

Found a bug, or painted an airline we missed? Open an issue or send a pull request. If you get one of these running on a real screen, please post a photo.

It's free. If you want to chip in, there's a [tip jar on Ko-fi](https://ko-fi.com/planewindow).

## Thanks

Made by [MapleHeavy](https://github.com/MapleHeavy) and [Claude](https://claude.com).

Inspired by [PlaneRadar](https://github.com/brokosz/PlaneRadar), which runs on the same screen, and by [Halo F1](https://halof1.com). None of their code is used here. The screen and touch drivers are Larry Bank's. The lettering is Barlow Condensed and Caveat.

Airline names belong to the airlines, and nobody here is connected to them. The paint jobs are our own take, with no logos.
