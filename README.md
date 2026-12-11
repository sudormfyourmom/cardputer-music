# Muzyka z Raspberry Pi na Cardputer ADV

Projekt składa się z serwera MP3 dla Raspberry Pi 4 i playera dla M5Stack Cardputer ADV. Serwer udostępnia playlistę oraz utwory przez lokalną sieć Wi-Fi; Cardputer odtwarza MP3 przez ES8311, wbudowany głośnik albo słuchawki.

Serwer działa jako usługa `cardputer-music` na Raspberry Pi. Pliki MP3 umieszczaj w katalogu `~/Music`.

## Co potrafi player

- pełnoekranowy, pionowy interfejs 135×240 z paskiem statusu (Wi-Fi, bateria, tryb AP),
- animowana płyta winylowa z losową poświatą, VU-meter i pasek postępu utworu,
- płynne, losowe podświetlenie RGB zsynchronizowane z głośnością muzyki,
- lista utworów przewijana z klawiatury, ekran pomocy, animowany splash,
- automatyczne przejście do następnego utworu,
- wyciszenie, regulacja głośności i odświeżanie playlisty bez restartu,
- konfiguracja Wi-Fi i serwera przez telefon (punkt dostępu) albo bezpośrednio na klawiaturze,
- polskie znaki w tytułach są zamieniane na czytelne odpowiedniki ASCII.

## Raspberry Pi 4

Szczegółowe kroki są w [server/README.md](server/README.md). Serwer używa Pythona z Raspberry Pi OS, nie wymaga instalowania pakietów i odczytuje MP3 z katalogu `~/Music`. Po uruchomieniu pod `http://ADRES_PI:8080/` dostępna jest strona z odtwarzaczem i wyszukiwarką utworów.

## Cardputer ADV

Najprostsza instalacja to strona [Web Flasher](web-flasher/). Po włączeniu GitHub Pages przez GitHub Actions można wgrać firmware z Chrome lub Edge bez instalowania PlatformIO. Sam firmware nie zawiera danych Wi-Fi. Po instalacji wpisz dane własnej sieci i serwera bezpośrednio na klawiaturze Cardputera albo połącz się z siecią konfiguracyjną `Cardputer-Music` (hasło `musicsetup`), otwórz `http://192.168.4.1` i wypełnij formularz. Formularz potrafi też zeskanować dostępne sieci Wi-Fi.

### Ręczne budowanie

Skrypt buduje firmware i od razu scala bootloader, tablicę partycji i aplikację w jeden obraz dla web flashera:

```powershell
.\tools\venv\Scripts\python.exe tools\build_firmware.py --version 1.1.0
```

Gotowy obraz trafia do [web-flasher/cardputer-music-player.bin](web-flasher/cardputer-music-player.bin). Wgrywa się go od adresu `0x0`:

```powershell
& "$env:USERPROFILE\.platformio\packages\tool-esptool\esptool.exe" --chip esp32s3 --port COMx write-flash 0x0 .\web-flasher\cardputer-music-player.bin
```

Podmień `COMx` na port USB Cardputera widoczny po podłączeniu urządzenia.

### Sterowanie

| Klawisz | Działanie |
| --- | --- |
| `Enter` | odtwarzaj / zatrzymaj |
| `Backspace` | zatrzymaj |
| `Tab` | lista utworów (Enter wybiera, Backspace wraca) |
| `Fn` + góra/dół | poprzedni / następny utwór |
| `Fn` + lewo/prawo | głośność |
| `M` | wycisz / włącz dźwięk |
| `R` | odśwież playlistę |
| `C` | zmiana ustawień Wi-Fi (z potwierdzeniem) |
| `H` | ekran pomocy |

## API serwera

- `GET /` — strona z odtwarzaczem w przeglądarce,
- `GET /api/health` — stan serwera,
- `GET /api/tracks` — lista plików MP3,
- `GET /api/track?id=0` — strumień MP3 (obsługuje `Range`).

Serwer jest przeznaczony do użycia w zaufanej sieci domowej i nie ma logowania.
