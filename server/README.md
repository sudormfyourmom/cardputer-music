# Serwer muzyki na Raspberry Pi 4

Serwer udostępnia pliki `.mp3` z katalogu `~/Music` urządzeniom w tej samej sieci lokalnej. Nie wymaga dodatkowych bibliotek Pythona. Pod `http://ADRES_PI:8080/` działa też prosta strona z odtwarzaczem, wyszukiwarką i listą utworów.

## Instalacja na Raspberry Pi OS

1. Skopiuj folder `server` na Raspberry Pi. Z komputera z Windows możesz użyć PowerShell (podmień login i adres Pi):

   ```powershell
   scp -r .\server USER@ADRES_PI:~/cardputer-project
   ```

2. Połącz się przez SSH i zainstaluj usługę, która uruchamia serwer automatycznie po starcie Pi:

   ```sh
   ssh USER@ADRES_PI
   bash ~/cardputer-project/install-on-rpi.sh
   ```

3. Skopiuj swoje MP3 do katalogu `~/Music`. Przykład z komputera:

   ```powershell
   scp .\piosenka.mp3 USER@ADRES_PI:~/Music/
   ```

Instalator wypisze adresy IP Raspberry Pi. Zapisz adres z tej samej sieci Wi-Fi co Cardputer.

## Ręczne uruchomienie

```sh
python3 music_server.py --directory ~/Music --host 0.0.0.0 --port 8080
```

Po instalacji sprawdź status usługi:

```sh
sudo systemctl status cardputer-music.service
```

## API i strona

- `GET http://ADRES_PI:8080/` — odtwarzacz w przeglądarce (wyszukiwarka + audio HTML5),
- `GET http://ADRES_PI:8080/api/health` — stan serwera,
- `GET http://ADRES_PI:8080/api/tracks` — lista utworów MP3,
- `GET http://ADRES_PI:8080/api/track?id=0` — strumień pierwszego utworu.

Strumień obsługuje nagłówek `Range`, więc przeglądarka może przewijać utwory, a player radzi sobie z ponownym połączeniem. Serwer nie ma logowania. Używaj go w zaufanej sieci lokalnej i nie przekierowuj portu 8080 z routera do Internetu.
