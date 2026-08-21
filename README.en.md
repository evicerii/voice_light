# voice_light

Voice on/off for a lamp: PC microphone → Python (Vosk) → HTTP → ESP32 → relay → bulb.

```
mic → voice_control.py → http://ESP_IP/on|/off → relay → lamp
```

Primary mode: **ESP as a client on home Wi‑Fi** (2.4 GHz, WPA2). SoftAP (`esp-light`) is kept as a fallback.

Russian README: [README.md](README.md)

## Demo

Working desk prototype: [media/demo-voice-light.mp4](media/demo-voice-light.mp4)

Open the file from the explorer or the link above in Cursor / VS Code (~3 MB in the repo).

## Layout

| Path | Purpose |
|------|---------|
| `voice_control.py` | voice control on the PC |
| `config.yaml` | runtime settings (ESP IP, phrases) |
| `config.example.yaml` | config template |
| `firmware/esp32_sta/` | sketch: ESP joins home Wi‑Fi + web `/on` `/off` |
| `firmware/esp32_softap/` | fallback: board hosts `esp-light` |
| `models/vosk-model-small-ru-0.22/` | speech recognition model |
| `media/demo-voice-light.mp4` | demo video |
| `requirements.txt` | Python dependencies |
| `.venv/` | virtualenv (created locally) |

## Hardware wiring

| Link | Wires |
|------|-------|
| ESP → relay | `VIN`→`DC+`, `GND`→`DC-`, `D26`→`IN`, relay jumper **H** |
| Mains 230 V | plug **live** → relay `COM` → `NO` → socket; plug **neutral** → socket |
| ESP power | USB from PC or a separate 5 V supply |

Do not use relay `NC`. Plug into the wall only after terminals are tight.

## 1. Flash ESP (home Wi‑Fi)

1. Arduino IDE → board **ESP32 Dev Module**, select the board COM port.
2. Open `firmware/esp32_sta/esp32_sta.ino`.
3. Set SSID and password for a **2.4 GHz** network (`WPA2-PSK`), upload.
4. Serial Monitor **115200** → wait for `IP: 192.168.x.x` and `Веб-сервер запущен` / server started.
5. From a PC on the **same** Wi‑Fi open `http://that_IP` — On / Off links.

First join to some routers can be slow (`reason=2` / `15`, then IP). Sketch timeout is up to 60 s.

If the IP changes after a router reboot, read the new one from Serial Monitor or reserve it in DHCP. It must match `esp_url` in `config.yaml`.

### SoftAP fallback

If home Wi‑Fi rejects the board: `firmware/esp32_softap/esp32_softap.ino`  
SSID **`esp-light`** / password **`12345678`**, URL `http://192.168.4.1`.  
Connect the PC to `esp-light` (no internet on the PC while on that network).

## 2. Speech model

Expected layout:

```
voice_light/models/vosk-model-small-ru-0.22/
  am/
  conf/
  graph/
  ivector/
  README
```

If missing, download [vosk-model-small-ru-0.22.zip](https://alphacephei.com/vosk/models/vosk-model-small-ru-0.22.zip) and unpack into `models/`.

## 3. Python

One-time setup:

```powershell
cd D:\pets\voice_light
python -m venv .venv
.\.venv\Scripts\Activate.ps1
pip install -r requirements.txt
copy config.example.yaml config.yaml
```

In `config.yaml` set the IP from Serial Monitor, e.g.:

```yaml
esp_url: "http://192.168.0.100"
```

## 4. Run voice control

1. PC on the same Wi‑Fi as the ESP (home router for STA mode).
2. ESP web page opens in the browser.
3. Run:

```powershell
cd D:\pets\voice_light
.\.venv\Scripts\Activate.ps1
python voice_control.py
```

Without activating the venv:

```powershell
D:\pets\voice_light\.venv\Scripts\python.exe D:\pets\voice_light\voice_control.py
```

Phrases (Russian): **«включи свет»** (turn light on), **«выключи свет»** (turn light off). Extend the list in `config.yaml`.

## `config.yaml` keys

| Key | Meaning |
|-----|---------|
| `esp_url` | ESP base URL, e.g. `http://192.168.0.100` |
| `model_path` | path to the Vosk model |
| `cooldown_sec` | pause between commands to avoid duplicates |
| `commands.on` / `commands.off` | substrings matched in recognized text |

## Troubleshooting

| Symptom | Check |
|---------|--------|
| `ModuleNotFoundError: sounddevice` | `.venv` activated, or run via `.venv\Scripts\python.exe` |
| ESP offline / `status=6` | router 2.4 GHz, **WPA2-PSK**, channel width 20 MHz |
| Browser `ERR_CONNECTION_TIMED_OUT` | current IP in Serial Monitor; PC on same `192.168.0.x` subnet |
| Voice hears, lamp silent | `esp_url` in `config.yaml`, ping ESP IP |
| Relay does not click | jumper `H`/`L`, pin `D26` |

## Security

Do not commit Wi‑Fi passwords or paste them in chats. `esp32_sta.ino` uses placeholder `YOUR_WIFI_PASSWORD` — set the real password only locally.

## Parts links (desk test, Ozon)

| Item | Link |
|------|------|
| ESP32 DevKit CH340 Type-C | https://www.ozon.ru/product/esp32-devkit-otladochnaya-plata-esp32-ch340-type-c-sovmestima-s-arduino-ide-2056333551/ |
| Relay 5 V 10 A, 1 ch, opto-isolated | https://www.ozon.ru/product/releynyy-modul-s-optorazvyazkoy-5v-10a-1-kanal-1681338928/ |
| Jumper wires 120 pcs (M/F) | https://www.ozon.ru/product/120-sht-provoda-peremychki-dlya-maketnyh-plat-soedinitelnye-provoda-dlya-moduley-kontrollerov-2078265319/ |
| E27 SmartBuy socket with terminal block | https://www.ozon.ru/product/patron-e27-smartbuy-plastikovyy-podvesnoy-s-klemmnoy-kolodkoy-sbe-lhp-tbb-e27-chernyy-1609292388/ |

More parts (optocoupler, WAGO, enclosure): [MATERIALS.md](MATERIALS.md).
