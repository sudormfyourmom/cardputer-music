#!/usr/bin/env python3
"""Small LAN music server for the Cardputer ADV player."""

from __future__ import annotations

import argparse
import html
import json
import os
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlparse

MUSIC_EXTENSIONS = {".mp3"}

PAGE_TEMPLATE = """<!doctype html>
<html lang="pl">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="color-scheme" content="dark">
<meta name="theme-color" content="#07131d">
<title>Cardputer Music - serwer</title>
<style>
  :root { color-scheme: dark; --bg:#07131d; --panel:#0e202b; --panel2:#142e3c; --line:#244251;
          --text:#e8f4fa; --muted:#7fa3b3; --accent:#35d4f4; --good:#4ade80; }
  * { box-sizing: border-box; }
  body { margin:0; min-height:100vh; font:16px/1.55 system-ui, sans-serif; color:var(--text);
         background:
           radial-gradient(900px 500px at 100% -10%, rgba(53,212,244,.16), transparent 60%),
           radial-gradient(700px 420px at -10% 100%, rgba(74,222,128,.10), transparent 60%),
           var(--bg); }
  .wrap { max-width:760px; margin:0 auto; padding:32px 20px 64px; }
  header { display:flex; align-items:center; gap:14px; margin-bottom:24px; }
  .disc { width:44px; height:44px; border-radius:50%; flex:none; position:relative;
          background:radial-gradient(circle at 35% 30%, #5ce4ff, #0b6d86 60%, #062a35);
          box-shadow:0 0 0 6px rgba(53,212,244,.10); }
  .disc::after { content:""; position:absolute; inset:17px; border-radius:50%;
                 background:var(--bg); box-shadow:0 0 0 3px rgba(53,212,244,.35); }
  h1 { margin:0; font-size:1.5rem; letter-spacing:.02em; }
  .sub { margin:2px 0 0; color:var(--muted); font-size:.9rem; }
  .pill { margin-left:auto; border:1px solid rgba(53,212,244,.35); background:rgba(53,212,244,.08);
          color:var(--accent); border-radius:999px; padding:6px 12px; font-size:.78rem;
          font-weight:700; letter-spacing:.04em; white-space:nowrap; }
  .player { position:sticky; top:12px; z-index:2; padding:18px; border:1px solid var(--line);
            border-radius:18px; background:linear-gradient(180deg, rgba(20,46,60,.94), rgba(14,32,43,.97));
            box-shadow:0 22px 50px rgba(0,0,0,.35); backdrop-filter:blur(8px); }
  .now-label { font-size:.72rem; letter-spacing:.14em; text-transform:uppercase; color:var(--muted);
               font-weight:700; }
  .now-title { margin:3px 0 12px; font-size:1.15rem; font-weight:700; color:var(--text);
               overflow:hidden; text-overflow:ellipsis; white-space:nowrap; }
  audio { width:100%; height:42px; }
  .toolbar { display:flex; gap:10px; margin:24px 0 14px; }
  input { flex:1; min-width:0; font:inherit; padding:11px 14px; border-radius:11px;
          border:1px solid var(--line); background:#091923; color:var(--text); outline:none; }
  input:focus { border-color:var(--accent); box-shadow:0 0 0 3px rgba(53,212,244,.15); }
  .list { display:flex; flex-direction:column; gap:6px; }
  .track { display:grid; grid-template-columns:38px minmax(0,1fr) auto; align-items:center; gap:12px;
           width:100%; padding:11px 13px; border:1px solid transparent; border-radius:11px;
           background:rgba(20,46,60,.55); color:var(--text); font:inherit; text-align:left;
           cursor:pointer; transition:border-color .12s, background .12s, transform .12s; }
  .track:hover { background:var(--panel2); border-color:var(--line); transform:translateX(2px); }
  .track.active { border-color:rgba(53,212,244,.55); background:rgba(53,212,244,.10); }
  .num { color:var(--muted); font-variant-numeric:tabular-nums; font-size:.82rem; }
  .track.active .num { color:var(--accent); }
  .name { overflow:hidden; text-overflow:ellipsis; white-space:nowrap; font-weight:600; }
  .album { color:var(--muted); font-size:.78rem; max-width:150px; overflow:hidden;
           text-overflow:ellipsis; white-space:nowrap; }
  .empty { padding:28px; text-align:center; color:var(--muted); border:1px dashed var(--line);
           border-radius:14px; }
  .foot { margin-top:28px; text-align:center; color:var(--muted); font-size:.8rem; }
  code { color:#8deaff; }
  @media (max-width:520px) {
    header { flex-wrap:wrap; }
    .pill { margin-left:0; }
    .album { display:none; }
    .track { grid-template-columns:34px minmax(0,1fr); }
  }
</style>
</head>
<body>
<div class="wrap">
  <header>
    <div class="disc"></div>
    <div>
      <h1>Cardputer Music</h1>
      <p class="sub">Lokalny serwer MP3 dla Raspberry Pi</p>
    </div>
    <span class="pill">{{COUNT}} utworow</span>
  </header>

  <section class="player">
    <div class="now-label">Teraz gra</div>
    <div class="now-title" id="now-title">Wybierz utwor z listy</div>
    <audio id="audio" controls preload="none"></audio>
  </section>

  <div class="toolbar">
    <input id="search" type="search" placeholder="Szukaj utworu lub albumu..." autocomplete="off">
  </div>

  <div class="list" id="list">
    {{TRACKS}}
  </div>

  <p class="foot">Otworz <code>http://ADRES_PI:8080/api/tracks</code>, aby zobaczyc liste JSON.
  Cardputer laczy sie z tym samym serwerem.</p>
</div>
<script>
  const audio = document.getElementById('audio');
  const nowTitle = document.getElementById('now-title');
  const buttons = Array.from(document.querySelectorAll('.track'));

  for (const button of buttons) {
    button.addEventListener('click', () => {
      for (const other of buttons) other.classList.remove('active');
      button.classList.add('active');
      nowTitle.textContent = button.dataset.title;
      audio.src = '/api/track?id=' + button.dataset.id;
      audio.play().catch(() => {});
    });
  }

  const search = document.getElementById('search');
  search.addEventListener('input', () => {
    const query = search.value.trim().toLowerCase();
    for (const button of buttons) {
      button.style.display = button.textContent.toLowerCase().includes(query) ? '' : 'none';
    }
  });
</script>
</body>
</html>"""


def get_tracks(music_dir: Path) -> list[Path]:
    """Return a stable, case-insensitively sorted list of MP3 files."""
    return sorted(
        (path for path in music_dir.rglob("*") if path.is_file() and path.suffix.lower() in MUSIC_EXTENSIONS),
        key=lambda path: str(path.relative_to(music_dir)).casefold(),
    )


def render_page(tracks: list[Path], music_dir: Path) -> str:
    items = []
    for index, path in enumerate(tracks):
        title = path.stem
        album = path.parent.name if path.parent != music_dir else ""
        items.append(
            f'<button class="track" data-id="{index}" '
            f'data-title="{html.escape(title, quote=True)}">'
            f'<span class="num">{index + 1:02d}</span>'
            f'<span class="name">{html.escape(title)}</span>'
            f'<span class="album">{html.escape(album)}</span>'
            f"</button>"
        )
    body = "\n".join(items)
    if not body:
        body = '<div class="empty">Brak plikow MP3. Wgraj utwory do katalogu <code>~/Music</code>.</div>'
    return PAGE_TEMPLATE.replace("{{TRACKS}}", body).replace("{{COUNT}}", str(len(tracks)))


class MusicHandler(BaseHTTPRequestHandler):
    server_version = "CardputerMusic/1.1"

    def log_message(self, fmt: str, *args: object) -> None:
        print(f"{self.client_address[0]} - {fmt % args}")

    def send_json(self, payload: object, status: int = 200) -> None:
        body = json.dumps(payload, ensure_ascii=False).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.end_headers()
        self.wfile.write(body)

    def send_html(self, body: str) -> None:
        encoded = body.encode("utf-8")
        self.send_response(200)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.send_header("Content-Length", str(len(encoded)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.end_headers()
        self.wfile.write(encoded)

    def parse_range(self, size: int) -> tuple[int, int] | None:
        header = self.headers.get("Range", "")
        if not header.startswith("bytes="):
            return None
        specification = header[6:].split(",", 1)[0].strip()
        try:
            start_text, end_text = specification.split("-", 1)
            if start_text:
                start = int(start_text)
                end = int(end_text) if end_text else size - 1
            else:
                length = int(end_text)
                if length <= 0:
                    return None
                start = max(0, size - length)
                end = size - 1
            if start < 0 or start >= size or start > end:
                return None
            return start, min(end, size - 1)
        except ValueError:
            return None

    def stream_track(self, track: Path) -> None:
        size = track.stat().st_size
        requested = self.parse_range(size)
        if requested is None and self.headers.get("Range"):
            self.send_response(416)
            self.send_header("Content-Range", f"bytes */{size}")
            self.send_header("Content-Length", "0")
            self.end_headers()
            return

        if requested:
            start, end = requested
            status = 206
        else:
            start, end = 0, max(0, size - 1)
            status = 200

        length = end - start + 1
        self.send_response(status)
        self.send_header("Content-Type", "audio/mpeg")
        self.send_header("Content-Length", str(length))
        self.send_header("Accept-Ranges", "bytes")
        self.send_header("Cache-Control", "no-store")
        if status == 206:
            self.send_header("Content-Range", f"bytes {start}-{end}/{size}")
        self.end_headers()

        try:
            with track.open("rb") as source:
                source.seek(start)
                remaining = length
                while remaining > 0:
                    chunk = source.read(min(16 * 1024, remaining))
                    if not chunk:
                        break
                    self.wfile.write(chunk)
                    remaining -= len(chunk)
        except (BrokenPipeError, ConnectionResetError):
            pass  # The player disconnected or skipped to another track.

    def do_GET(self) -> None:  # noqa: N802 - BaseHTTPRequestHandler API
        parsed = urlparse(self.path)

        if parsed.path == "/api/health":
            self.send_json({"ok": True, "service": "cardputer-music", "version": "1.1"})
            return

        if parsed.path == "/favicon.ico":
            self.send_response(204)
            self.end_headers()
            return

        tracks = get_tracks(self.server.music_dir)

        if parsed.path == "/api/tracks":
            result = [
                {
                    "id": index,
                    "title": path.stem,
                    "album": path.parent.name if path.parent != self.server.music_dir else "",
                }
                for index, path in enumerate(tracks)
            ]
            self.send_json(result)
            return

        if parsed.path == "/api/track":
            query = parse_qs(parsed.query)
            try:
                track_id = int(query.get("id", [""])[0])
                if track_id < 0:
                    raise IndexError
                track = tracks[track_id]
            except (ValueError, IndexError):
                self.send_json({"error": "track not found"}, 404)
                return
            self.stream_track(track)
            return

        if parsed.path in ("/", "/index.html"):
            self.send_html(render_page(tracks, self.server.music_dir))
            return

        self.send_json({"error": "not found"}, 404)


class MusicServer(ThreadingHTTPServer):
    daemon_threads = True
    allow_reuse_address = True


def main() -> None:
    parser = argparse.ArgumentParser(description="Stream a local MP3 folder to Cardputer ADV.")
    parser.add_argument("--directory", type=Path, default=Path(os.environ.get("MUSIC_DIR", "~/Music")).expanduser())
    parser.add_argument("--host", default="0.0.0.0", help="Listen address (default: all network interfaces).")
    parser.add_argument("--port", type=int, default=8080)
    args = parser.parse_args()

    music_dir = args.directory.resolve()
    if not music_dir.is_dir():
        parser.error(f"music directory does not exist: {music_dir}")

    httpd = MusicServer((args.host, args.port), MusicHandler)
    httpd.music_dir = music_dir
    print(f"Serving {music_dir} on http://{args.host}:{args.port}")
    print(f"Tracks: {len(get_tracks(music_dir))}; press Ctrl+C to stop.")
    try:
        httpd.serve_forever()
    except KeyboardInterrupt:
        print("\nStopping music server.")
    finally:
        httpd.server_close()


if __name__ == "__main__":
    main()
