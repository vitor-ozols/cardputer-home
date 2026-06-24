from fastapi import APIRouter, Query

from app.config import get_settings
from app.services.navidrome_client import NavidromeClient

router = APIRouter()


def client() -> NavidromeClient:
    return NavidromeClient(get_settings())


@router.get("/status")
def status() -> dict:
    return client().health()


@router.get("/playlists")
def playlists() -> dict:
    return client().playlists()


@router.get("/playlists/{playlist_id}/songs")
def playlist_songs(playlist_id: str) -> dict:
    return client().playlist_songs(playlist_id)


@router.get("/songs/{song_id}")
def song(song_id: str) -> dict:
    return client().song(song_id)


@router.get("/stream/{song_id}")
def stream(song_id: str, bitrate: int = 64, mono: bool = True, sample_rate: int = 22050):
    bitrate = bitrate if bitrate in {48, 64, 96} else 64
    sample_rate = sample_rate if sample_rate in {22050, 44100} else 22050
    return client().stream(song_id, bitrate, mono, sample_rate)


@router.get("/search")
def search(q: str = Query(min_length=1, max_length=80)) -> dict:
    return client().search(q)

