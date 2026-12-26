`esptool-s3.js` is Espressif's esptool-js 0.8.0 (Apache-2.0, see LICENSE-esptool-js) with esp-flasher-stub (Apache-2.0 or MIT), pako (MIT and Zlib) and atob-lite (MIT), bundled for the ESP32-S3 only.

To rebuild it, copy `entry.js` and `bundle.mjs` to an empty folder, then:

    npm init -y && npm i esptool-js@0.8.0 esbuild && node bundle.mjs
