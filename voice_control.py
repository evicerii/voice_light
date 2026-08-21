"""
Голосовое управление лампой через ESP32 SoftAP.

ПК должен быть в сети esp-light (пароль 12345678).
Фразы: «включи свет», «выключи свет».
"""

from __future__ import annotations

import json
import queue
import sys
import time
from pathlib import Path

import requests
import sounddevice as sd
import yaml
from vosk import KaldiRecognizer, Model

ROOT = Path(__file__).resolve().parent
DEFAULT_CONFIG = ROOT / "config.yaml"
EXAMPLE_CONFIG = ROOT / "config.example.yaml"


def load_config(path: Path) -> dict:
    if not path.exists():
        if EXAMPLE_CONFIG.exists() and path == DEFAULT_CONFIG:
            DEFAULT_CONFIG.write_text(
                EXAMPLE_CONFIG.read_text(encoding="utf-8"),
                encoding="utf-8",
            )
            print(f"Создан {DEFAULT_CONFIG.name} из примера. При необходимости отредактируйте.")
        else:
            raise FileNotFoundError(f"Нет конфига: {path}")
    with path.open(encoding="utf-8") as f:
        return yaml.safe_load(f)


def resolve_model_path(raw: str) -> Path:
    p = Path(raw)
    if not p.is_absolute():
        p = ROOT / p
    if not p.exists():
        raise FileNotFoundError(
            f"Модель Vosk не найдена: {p}\n"
            "Скачайте https://alphacephei.com/vosk/models/vosk-model-small-ru-0.22.zip\n"
            f"и распакуйте в {ROOT / 'models'}"
        )
    return p


def send_command(esp_url: str, path: str) -> None:
    url = esp_url.rstrip("/") + path
    try:
        r = requests.get(url, timeout=2)
        r.raise_for_status()
        print(f"  → {path} OK")
    except requests.RequestException as e:
        print(f"  → {path} ошибка: {e}")


def match_command(text: str, phrases: list[str]) -> bool:
    return any(p in text for p in phrases)


def main() -> int:
    cfg_path = Path(sys.argv[1]) if len(sys.argv) > 1 else DEFAULT_CONFIG
    cfg = load_config(cfg_path)

    esp_url = cfg["esp_url"]
    sample_rate = int(cfg.get("sample_rate", 16000))
    cooldown = float(cfg.get("cooldown_sec", 1.5))
    commands = cfg.get("commands", {})
    on_phrases = [p.lower() for p in commands.get("on", ["включи свет"])]
    off_phrases = [p.lower() for p in commands.get("off", ["выключи свет"])]

    model_path = resolve_model_path(cfg["model_path"])
    print(f"Модель: {model_path}")
    print(f"ESP:    {esp_url}")
    print("Проверка связи с ESP...")
    try:
        requests.get(esp_url, timeout=2)
        print("ESP отвечает.")
    except requests.RequestException:
        print(
            "ESP не отвечает. Подключите ПК к Wi‑Fi esp-light "
            "(пароль 12345678) и откройте http://192.168.4.1 в браузере."
        )

    model = Model(str(model_path))
    rec = KaldiRecognizer(model, sample_rate)
    audio_q: queue.Queue[bytes] = queue.Queue()

    def callback(indata, frames, time_info, status) -> None:  # noqa: ARG001
        if status:
            print(status, file=sys.stderr)
        audio_q.put(bytes(indata))

    last_cmd_at = 0.0
    print("Слушаю. Скажите: «включи свет» / «выключи свет». Ctrl+C — выход.")

    with sd.RawInputStream(
        samplerate=sample_rate,
        blocksize=8000,
        dtype="int16",
        channels=1,
        callback=callback,
    ):
        while True:
            data = audio_q.get()
            if not rec.AcceptWaveform(data):
                continue

            text = json.loads(rec.Result()).get("text", "").lower().strip()
            if not text:
                continue

            print(f"> {text}")
            now = time.monotonic()
            if now - last_cmd_at < cooldown:
                continue

            if match_command(text, on_phrases):
                send_command(esp_url, "/on")
                last_cmd_at = now
            elif match_command(text, off_phrases):
                send_command(esp_url, "/off")
                last_cmd_at = now

    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except KeyboardInterrupt:
        print("\nСтоп.")
        raise SystemExit(0)
