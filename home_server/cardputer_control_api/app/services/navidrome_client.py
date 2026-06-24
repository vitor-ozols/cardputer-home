import hashlib
from urllib.parse import urlencode

import httpx
from fastapi import HTTPException
from fastapi.responses import StreamingResponse

from app.config import Settings
from app.utils.security import validate_safe_id


class NavidromeClient:
    def __init__(self, settings: Settings):
        self.settings = settings

    def _params(self) -> dict[str, str]:
        token = hashlib.md5(
            f"{self.settings.navidrome_password}{self.settings.navidrome_salt}".encode()
        ).hexdigest()
        return {
            "u": self.settings.navidrome_username,
            "s": self.settings.navidrome_salt,
            "t": token,
            "v": self.settings.navidrome_api_version,
            "c": self.settings.navidrome_client_name,
            "f": "json",
        }

    def _url(self, path: str) -> str:
        return f"{self.settings.navidrome_base_url.rstrip('/')}/rest/{path}"

    def _configured(self) -> bool:
        return bool(self.settings.navidrome_username and self.settings.navidrome_password)

    def get(self, path: str, params: dict | None = None) -> dict:
        if not self._configured():
            raise HTTPException(503, "Navidrome nao configurado")
        query = self._params()
        query.update(params or {})
        try:
            response = httpx.get(self._url(path), params=query, timeout=10)
            response.raise_for_status()
            return response.json().get("subsonic-response", {})
        except httpx.HTTPError as exc:
            raise HTTPException(502, f"Navidrome offline: {exc.__class__.__name__}") from exc

    def health(self) -> dict:
        if not self._configured():
            return {"ok": False, "navidrome_ok": False}
        try:
            response = httpx.get(self._url("ping.view"), params=self._params(), timeout=1.5)
            response.raise_for_status()
            data = response.json().get("subsonic-response", {})
            return {"ok": data.get("status") == "ok", "navidrome_ok": data.get("status") == "ok"}
        except (httpx.HTTPError, ValueError):
            return {"ok": False, "navidrome_ok": False}

    def playlists(self) -> dict:
        data = self.get("getPlaylists.view")
        items = []
        for item in data.get("playlists", {}).get("playlist", []):
            items.append({"id": item.get("id"), "name": item.get("name"), "song_count": item.get("songCount", 0)})
        return {"items": items[:50]}

    def playlist_songs(self, playlist_id: str) -> dict:
        validate_safe_id(playlist_id, "playlist_id")
        data = self.get("getPlaylist.view", {"id": playlist_id})
        songs = data.get("playlist", {}).get("entry", [])
        return {"playlist_id": playlist_id, "items": [self._song_summary(song) for song in songs[:80]]}

    def song(self, song_id: str) -> dict:
        validate_safe_id(song_id, "song_id")
        data = self.get("getSong.view", {"id": song_id})
        song = self._song_summary(data.get("song", {}))
        song["stream_url"] = f"/api/navidrome/stream/{song_id}?bitrate={self.settings.default_audio_bitrate}&mono=true&sample_rate={self.settings.default_audio_sample_rate}"
        return song

    def search(self, query: str) -> dict:
        if len(query) > 80:
            query = query[:80]
        data = self.get("search3.view", {"query": query, "songCount": "20"})
        songs = data.get("searchResult3", {}).get("song", [])
        return {"items": [self._song_summary(song) for song in songs[:20]]}

    def stream_url(self, song_id: str) -> str:
        validate_safe_id(song_id, "song_id")
        params = self._params()
        params["id"] = song_id
        return f"{self._url('stream.view')}?{urlencode(params)}"

    def stream(self, song_id: str, bitrate: int, mono: bool, sample_rate: int):
        source = self.stream_url(song_id)
        if not self.settings.allow_ffmpeg_transcode:
            def proxy_chunks():
                with httpx.stream("GET", source, timeout=None) as response:
                    response.raise_for_status()
                    for chunk in response.iter_bytes(8192):
                        if chunk:
                            yield chunk

            return StreamingResponse(proxy_chunks(), media_type="audio/mpeg")
        args = [
            self.settings.ffmpeg_path,
            "-hide_banner",
            "-loglevel",
            "error",
            "-i",
            source,
            "-vn",
            "-ac",
            "1" if mono else "2",
            "-ar",
            str(sample_rate),
            "-b:a",
            f"{bitrate}k",
            "-f",
            "mp3",
            "-",
        ]
        import subprocess

        proc = subprocess.Popen(args, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)

        def chunks():
            assert proc.stdout is not None
            try:
                while True:
                    chunk = proc.stdout.read(8192)
                    if not chunk:
                        break
                    yield chunk
            finally:
                proc.kill()

        return StreamingResponse(chunks(), media_type="audio/mpeg")

    def _song_summary(self, song: dict) -> dict:
        return {
            "id": song.get("id", ""),
            "title": song.get("title", ""),
            "artist": song.get("artist", ""),
            "album": song.get("album", ""),
            "duration": song.get("duration", 0),
        }
