# Cardputer Music

Stream MP3 files from a Raspberry Pi 4 to an M5Stack Cardputer ADV over local Wi-Fi. Listen through the built-in speaker or headphones, or open the player in a browser.

[Install with Web Flasher](https://sudormfyourmom.github.io/cardputer-music/) · [Download firmware](https://github.com/sudormfyourmom/cardputer-music/releases/latest) · [Server setup](server/README.md)

## Get started

1. [Install the Python server](server/README.md) on your Pi. Copy MP3 files into `~/Music` and open `http://PI_ADDRESS:8080/` using the IP address of your Pi. Keep the server on a trusted network because it has no authentication.
2. Back up your Cardputer ADV. Flashing replaces the existing firmware and erasing flash removes saved settings. Connect a USB-C data cable and open the [web flasher](https://sudormfyourmom.github.io/cardputer-music/) in desktop Chrome or Edge.
3. Enter your Wi-Fi details, the Pi address and port `8080` on the device. Alternatively, join `Cardputer-Music` with password `musicsetup` and open `http://192.168.4.1` on your phone. The setup page can scan for nearby networks.
4. Press **Tab** to browse the playlist and **Enter** to play. The player advances automatically.

## Player controls

The 240 × 135 landscape display shows Wi-Fi and battery status, a spinning record, a VU meter and track progress. The RGB LED reacts to the audio level. The player converts Polish letters in track titles to ASCII for display.

| Key | Action |
| --- | --- |
| Enter | Play or stop |
| Backspace | Stop or leave the playlist |
| Tab | Open the playlist |
| Fn + Up / Down | Previous or next track |
| Fn + Left / Right | Adjust volume |
| M | Mute or unmute |
| R | Refresh the playlist |
| C | Reopen Wi-Fi setup after confirmation |
| H | Show controls |

## Build and flash manually

Install Python 3, PlatformIO Core and esptool 5 in an active virtual environment. From the repository root, run

```sh
python -m pip install platformio "esptool>=5,<6"
python tools/build_firmware.py --version 1.1.1
```

The build script compiles [firmware/cardputer-music](firmware/cardputer-music) and merges the bootloader, partition table, OTA data and application. To flash the merged image, replace PORT with the USB serial port, such as COM5 or /dev/ttyACM0.

```sh
esptool --chip esp32s3 --port PORT write-flash 0x0 web-flasher/cardputer-music-player.bin
```

See the [web flasher guide](web-flasher/README.md) for setup controls and the [server guide](server/README.md) for API details.
