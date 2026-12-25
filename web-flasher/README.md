# Cardputer Music Web Flasher

Open the [installer](https://sudormfyourmom.github.io/cardputer-music/) in desktop Chrome or Edge over HTTPS. Connect the Cardputer ADV with a USB-C data cable, choose the serial port and wait for the device to restart. Back up your device before replacing firmware or erasing flash.

ESP Web Tools writes the merged ESP32-S3 image at offset `0x0`. The public image contains no home Wi-Fi credentials. The device saves your settings in nonvolatile storage.

## First boot

Join `Cardputer-Music` with password `musicsetup` and open `http://192.168.4.1`. Scan for your network, enter its password and supply the Raspberry Pi hostname or IP address and server port.

You can also configure the player on its keyboard. Use Fn + Up/Down to switch fields and Fn + Left/Right to move the cursor. Enter advances or saves on the port field. Backspace deletes a character, Ctrl + Backspace clears the field and Fn + R restarts the device in setup mode.

## Publishing

Follow the [build instructions](../README.md#build-and-flash-manually) to compile `firmware/cardputer-music`. The script saves `cardputer-music-player.bin` here and updates `manifest.json` when you supply `--version`.

Select GitHub Actions under Settings → Pages. The workflow in `.github/workflows/pages.yml` deploys this directory when changes are pushed to main.
