# Raspberry Pi MP3 server

The server scans `~/Music` recursively and serves MP3 files, a searchable browser player and a JSON playlist. It uses the Python standard library. Use a trusted LAN only. The server has no authentication. Do not forward port 8080 to the internet.

## Install on Raspberry Pi OS

From the repository root on your computer, replace USER and PI_ADDRESS with the Raspberry Pi username and address.

```sh
scp -r server USER@PI_ADDRESS:~/cardputer-project
ssh USER@PI_ADDRESS
```

On the Pi, install the service and check its status.

```sh
bash ~/cardputer-project/install-on-rpi.sh
sudo systemctl status cardputer-music.service
```

The installer enables automatic startup and prints the IP addresses. Choose the address reachable from the Cardputer Wi-Fi network. Copy your files from your computer with `scp song.mp3 USER@PI_ADDRESS:~/Music/`.

## Run manually

Instead of installing the service, run this command from the server directory.

```sh
python3 music_server.py --directory ~/Music --host 0.0.0.0 --port 8080
```

## HTTP endpoints

Open `http://PI_ADDRESS:8080/` in a browser.

| Request | Response |
| --- | --- |
| GET / | Browser player with search |
| GET /api/health | Server status |
| GET /api/tracks | MP3 playlist |
| GET /api/track?id=0 | First track with HTTP Range support for seeking |
