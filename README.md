# Cardputer Music

Gotowy firmware BIN i instalator przeglądarkowy dla M5Stack Cardputer ADV z ESP32-S3.

## Instalacja

Otwórz GitHub Pages w Chrome lub Edge, podłącz Cardputera przewodem USB-C z transmisją danych i kliknij **Wgraj firmware**. Wybierz port USB w oknie przeglądarki. Instalacja zastępuje dotychczasowe firmware.

Jeśli strona Pages jeszcze nie działa, pobierz `cardputer-music-player.bin` z tego repozytorium i wgraj go przez `esptool` na adres `0x0` dla układu ESP32-S3.

## Pierwsze uruchomienie

1. Po flashowaniu Cardputer uruchamia sieć konfiguracyjną `Cardputer-Music` (hasło `musicsetup`).
2. Połącz telefon lub komputer z tą siecią i otwórz `http://192.168.4.1`.
3. Wpisz dane własnej sieci Wi-Fi oraz host i port serwera muzyki Raspberry Pi.
4. Zapisz ustawienia. Dane Wi-Fi są przechowywane na urządzeniu, nie w publicznym pliku BIN.

Możesz też podać ustawienia z klawiatury Cardputera: Fn+góra/dół wybiera pole, Fn+lewo/prawo przesuwa kursor, Enter przechodzi dalej lub zapisuje, Backspace usuwa znak, a Ctrl+Backspace czyści pole.

## GitHub Pages

Workflow z `.github/workflows/pages.yml` publikuje pliki instalatora z głównego katalogu repozytorium. W ustawieniach repozytorium wybierz **Settings → Pages → Build and deployment → GitHub Actions**. Po zakończeniu workflow adres strony pojawi się w podsumowaniu wdrożenia.

Instalator korzysta z ESP Web Tools i przeglądarkowego Web Serial. Repozytorium zawiera gotowy plik BIN oraz stronę instalatora; źródła firmware nie są dołączone.
