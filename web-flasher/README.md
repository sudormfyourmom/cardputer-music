# Cardputer Music Web Flasher

Ten katalog jest gotową stroną do publikacji na GitHub Pages. W repozytorium włącz **Settings → Pages** i wybierz **GitHub Actions** jako źródło — workflow `.github/workflows/pages.yml` opublikuje stronę automatycznie.

Instalator używa ESP Web Tools w Chrome/Edge przez HTTPS. Wgrywa scalony obraz ESP32-S3 od adresu `0x0`, więc użytkownik nie potrzebuje esptool ani PlatformIO.

Po instalacji firmware startuje w trybie konfiguracji, jeśli nie ma jeszcze zapisanych danych:

- SSID: `Cardputer-Music`
- Hasło: `musicsetup`
- Strona konfiguracji: `http://192.168.4.1`

Formularz pozwala zeskanować sieci Wi-Fi, podać hasło, adres IP/nazwę hosta Raspberry Pi oraz port serwera. Dane trafiają do NVS Cardputera i nie są częścią publicznego obrazu.

Te same wartości można wpisać na klawiaturze Cardputera: Fn+góra/dół wybiera pole, Fn+lewo/prawo przesuwa kursor, Enter przechodzi dalej lub zapisuje na polu portu, Backspace kasuje, Ctrl+Backspace czyści pole. Fn+R restartuje urządzenie z poziomu trybu konfiguracji.

Po instalacji: `Enter` odtwarza, `Backspace` zatrzymuje, `Tab` otwiera playlistę, `M` wycisza, `R` odświeża listę, `C` otwiera ustawienia Wi-Fi, a `H` pokazuje pomoc.

## Przebudowa obrazu

```powershell
.\tools\venv\Scripts\python.exe tools\build_firmware.py --version X.Y.Z
```

Skrypt kompiluje `firmware/hello-world`, scala bootloader + partycje + OTA data + aplikację i zapisuje wynik jako `cardputer-music-player.bin` w tym katalogu. Opcja `--version` aktualizuje też `manifest.json`.
