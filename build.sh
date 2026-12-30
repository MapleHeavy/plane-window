#!/usr/bin/env bash
# Compiles the firmware with arduino-cli. Run it from this folder. Output lands in out/, and the website's copy gets it too, with today's date as the version.
set -e
arduino-cli config init --overwrite >/dev/null
arduino-cli config set board_manager.additional_urls https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
arduino-cli core update-index && arduino-cli core install esp32:esp32@3.3.7
arduino-cli lib install ArduinoJson@7.3.0 WiFiManager@2.0.17 bb_spi_lcd@2.7.1 bb_captouch@1.3.2
arduino-cli compile --fqbn esp32:esp32:esp32s3:FlashSize=4M,PartitionScheme=huge_app,PSRAM=opi,USBMode=hwcdc,CDCOnBoot=cdc --output-dir out firmware/PlaneWindow
cp out/PlaneWindow.ino.bin public/firmware/planewindow.bin
for f in bootloader partitions; do cp out/PlaneWindow.ino.$f.bin public/firmware/$f.bin; done
sed -i.bak "s/\"version\":\"[^\"]*\"/\"version\":\"$(date +%Y.%m.%d)\"/" public/firmware/manifest.json && rm public/firmware/manifest.json.bak
