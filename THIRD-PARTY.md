# Other people's work in here

Everything written for Plane Window is under the MIT licence: the code, the 3D models, the drawing and the pictures. These parts come from other people and keep their own licences.

## Inside the built firmware (`public/firmware/planewindow.bin`)

| Part | Version | Licence |
|---|---|---|
| [bb_spi_lcd](https://github.com/bitbank2/bb_spi_lcd), Larry Bank | 2.7.1 | GPL 3.0 or later |
| [bb_captouch](https://github.com/bitbank2/bb_captouch), Larry Bank | 1.3.2 | Apache 2.0 |
| [ArduinoJson](https://github.com/bblanchon/ArduinoJson), Benoit Blanchon | 7.3.0 | MIT |
| [WiFiManager](https://github.com/tzapu/WiFiManager), tzapu | 2.0.17 | MIT |
| [Arduino core for ESP32](https://github.com/espressif/arduino-esp32), Espressif | 3.3.7 | LGPL 2.1 or later, with Apache 2.0 parts |

Because bb_spi_lcd 2.7.1 is GPL, **the finished firmware file as a whole is GPL 3.0**. If you pass it on, pass on the source too. That's this project plus the versions above, and `build.sh` fetches them and puts it together. Our own source files are still MIT, so you can use them anywhere else.

## Lettering

Barlow Condensed and Caveat, both under the SIL Open Font License 1.1. The files and the licence are in `web/fonts`. `pw_font.h` is made from them, so it's under the same licence.

## Map

Airports from [OurAirports](https://ourairports.com/data/), coastlines and lakes from [Natural Earth](https://www.naturalearthdata.com). Both are public domain.

## Loaded from the web by the site

[ESP Web Tools](https://esphome.github.io/esp-web-tools/) 10.5.2 (Apache 2.0) runs the install button. The page's text uses Barlow from Google Fonts.

## Live data

The flight, route and weather services each have their own terms, and most are for personal use only. The MIT licence covers this code, not their data. If you want to sell something built on this, sort out your own data first.
