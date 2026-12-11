#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "$0")" && pwd)"
APP_DIR="$HOME/cardputer-music"
MUSIC_DIR="$HOME/Music"
SERVICE_FILE="$(mktemp)"
trap 'rm -f "$SERVICE_FILE"' EXIT

case "$HOME" in
  *' '*) echo "Home directory paths with spaces are not supported." >&2; exit 1 ;;
esac

mkdir -p "$APP_DIR" "$MUSIC_DIR"
install -m 755 "$SCRIPT_DIR/music_server.py" "$APP_DIR/music_server.py"

cat > "$SERVICE_FILE" <<UNIT
[Unit]
Description=Cardputer ADV music server
After=network-online.target
Wants=network-online.target

[Service]
Type=simple
User=$(id -un)
WorkingDirectory=$APP_DIR
ExecStart=/usr/bin/python3 $APP_DIR/music_server.py --directory $MUSIC_DIR --host 0.0.0.0 --port 8080
Restart=on-failure
RestartSec=3

[Install]
WantedBy=multi-user.target
UNIT

sudo install -m 644 "$SERVICE_FILE" /etc/systemd/system/cardputer-music.service
sudo systemctl daemon-reload
sudo systemctl enable --now cardputer-music.service

echo "Server enabled. Raspberry Pi addresses:"
hostname -I
echo "Copy MP3 files into: $MUSIC_DIR"
echo "Check status with: sudo systemctl status cardputer-music.service"
