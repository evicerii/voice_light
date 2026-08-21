# voice_light

English: [README.en.md](README.en.md)

Голосовое включение/выключение лампы: микрофон ПК → Python (Vosk) → HTTP → ESP32 → реле → лампа.

```
микрофон → voice_control.py → http://IP_ESP/on|/off → реле → лампа
```

Сейчас основной режим — **ESP в домашней Wi‑Fi** (2.4 ГГц, WPA2). SoftAP (`esp-light`) оставлен как запасной вариант.

## Демо

Рабочий прототип на столе: [media/demo-voice-light.mp4](media/demo-voice-light.mp4)

В Cursor / VS Code откройте файл из проводника или по ссылке выше — видео лежит в репозитории (~3 МБ).

## Состав

| Путь | Назначение |
|------|------------|
| `voice_control.py` | голос на ПК |
| `config.yaml` | рабочие настройки (IP ESP, фразы) |
| `config.example.yaml` | пример конфига |
| `firmware/esp32_sta/` | скетч: ESP клиент домашней сети + веб `/on` `/off` |
| `firmware/esp32_softap/` | запасной скетч: плата сама раздаёт `esp-light` |
| `models/vosk-model-small-ru-0.22/` | модель распознавания речи |
| `media/demo-voice-light.mp4` | демо-видео прототипа |
| `requirements.txt` | зависимости Python |
| `.venv/` | виртуальное окружение (создаётся локально) |

## Железо

| Связь | Провода |
|-------|---------|
| ESP → реле | `VIN`→`DC+`, `GND`→`DC-`, `D26`→`IN`, перемычка реле **H** |
| 220 В | вилка **фаза** → `COM` реле → `NO` → патрон; вилка **ноль** → патрон |
| Питание ESP | USB с ПК или отдельный 5 В |

## 1. Прошивка ESP (домашняя сеть)

1. Arduino IDE → плата **ESP32 Dev Module**, порт COM платы.
2. Откройте `firmware/esp32_sta/esp32_sta.ino`.
3. Впишите SSID и пароль сети **2.4 ГГц** (`WPA2-PSK`), залейте.
4. Монитор порта **115200** → дождитесь строк `IP: 192.168.x.x` и `Веб-сервер запущен`.
5. С ПК в **той же** Wi‑Fi откройте в браузере `http://этот_IP` — кнопки «Включить» / «Выключить».

Первое подключение к роутеру иногда долгое (отказы `reason=2`/`15`, потом IP) — в скетче таймаут до 60 с.

Если IP после перезагрузки роутера меняется — смотрите новый в мониторе или закрепите адрес за ESP в DHCP роутера. Этот IP должен совпадать с `esp_url` в `config.yaml`.

### Запасной SoftAP

Если домашний Wi‑Fi не пускает плату: `firmware/esp32_softap/esp32_softap.ino`  
Сеть **`esp-light`** / пароль **`12345678`**, адрес `http://192.168.4.1`.  
ПК подключаете к `esp-light` (интернета на ПК в этот момент не будет).

## 2. Модель речи

Уже должна лежать так:

```
voice_light/models/vosk-model-small-ru-0.22/
  am/
  conf/
  graph/
  ivector/
  README
```

Если нет — скачайте [vosk-model-small-ru-0.22.zip](https://alphacephei.com/vosk/models/vosk-model-small-ru-0.22.zip) и распакуйте в `models/`.

## 3. Python

Один раз:

```powershell
cd D:\pets\voice_light
python -m venv .venv
.\.venv\Scripts\Activate.ps1
pip install -r requirements.txt
copy config.example.yaml config.yaml
```

В `config.yaml` укажите IP из монитора порта, например:

```yaml
esp_url: "http://192.168.0.100"
```

## 4. Запуск голоса

1. ПК в той же Wi‑Fi, что и ESP (для STA — домашний роутер).
2. В браузере страница ESP открывается.
3. Запуск:

```powershell
cd D:\pets\voice_light
.\.venv\Scripts\Activate.ps1
python voice_control.py
```

Без активации venv:

```powershell
D:\pets\voice_light\.venv\Scripts\python.exe D:\pets\voice_light\voice_control.py
```

Фразы: **«включи свет»**, **«выключи свет»** (список можно расширить в `config.yaml`).

## Настройки `config.yaml`

| Ключ | Смысл |
|------|--------|
| `esp_url` | адрес ESP, например `http://192.168.0.100` |
| `model_path` | путь к модели Vosk |
| `cooldown_sec` | пауза между командами, чтобы не дублировать |
| `commands.on` / `commands.off` | подстроки в распознанном тексте |

## Типичные проблемы

| Симптом | Что проверить |
|---------|----------------|
| `ModuleNotFoundError: sounddevice` | активирован ли `.venv`, или запуск через `.venv\Scripts\python.exe` |
| ESP не в сети / `status=6` | роутер 2.4 ГГц, **WPA2-PSK**, ширина канала 20 МГц |
| Браузер `ERR_CONNECTION_TIMED_OUT` | актуальный IP в мониторе; ПК в той же подсети `192.168.0.x` |
| Голос слышит, лампа молчит | `esp_url` в `config.yaml`, пинг IP ESP |
| Реле не щёлкает | перемычка `H`/`L`, пин `D26` |

## Безопасность

Пароль Wi‑Fi не храните в git и не светите в чатах. В `esp32_sta.ino` стоит плейсхолдер `YOUR_WIFI_PASSWORD` — подставьте пароль только локально.

## Ссылки на комплектующие для теста


| Что | Ссылка |
|-----|--------|
| ESP32 DevKit CH340 Type-C | https://www.ozon.ru/product/esp32-devkit-otladochnaya-plata-esp32-ch340-type-c-sovmestima-s-arduino-ide-2056333551/ |
| Реле 5 В 10 А, 1 канал, опторазвязка | https://www.ozon.ru/product/releynyy-modul-s-optorazvyazkoy-5v-10a-1-kanal-1681338928/ |
| Перемычки 120 шт (папа/мама) | https://www.ozon.ru/product/120-sht-provoda-peremychki-dlya-maketnyh-plat-soedinitelnye-provoda-dlya-moduley-kontrollerov-2078265319/ |
| Патрон E27 SmartBuy с клеммной колодкой | https://www.ozon.ru/product/patron-e27-smartbuy-plastikovyy-podvesnoy-s-klemmnoy-kolodkoy-sbe-lhp-tbb-e27-chernyy-1609292388/ |
