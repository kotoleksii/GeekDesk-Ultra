# Stage 8A.W1 — Wi-Fi-first candidate (2026-12-04)

Статус: SOURCE NOT APPROVED. USB discovery заблоковано, але Wi-Fi розробка продовжується. Новий номер етапу обрано, щоб відокремити паралельну гілку від незавершеної апаратної кваліфікації Stage 8A.2.

## Зміни

- WifiDiagnostics: лише RAM, відстежує спостережені переходи онлайн → офлайн та тривалість спостереженого стану за монотонним часом Runtime. Не рахує початковий offline як розрив, повторне спостереження не перезапускає таймер; швидкі непомічені розриви можуть бути пропущені. Не пише Flash.
- Existing authenticated GET /api/status: wifiDisconnectsObserved, wifiObservedStateSeconds, wifiRssiDbm (null offline), otaSupported=false. Без нового endpoint, без паролів, SSID або токенів. Нові поля поки не показані окремим UI. JSON capacity 512, overflow fail-closed. Оновлено маркування candidate у коді та майбутньому build manifest.
- Host runners: не перекласифіковують /usr/include через -isystem; інші шляхи json-c залишаються системними. Це виправляє Linux include_next math.h failure, виявлений у першому прогоні. Збережено -Werror.
- Старі бінарні артефакти вилучено з нового пакета; історичні QA-звіти збережено.

## QA

Native C++11: 448 assertions/checks + 1 scoped probe = 449; UBSan: 449; Python: 39. Див. QA-native-stage8AW1.log, QA-ubsan-stage8AW1.log, QA-python-stage8AW1.log. ESP8266 build заблоковано: PlatformIO не встановлено в поточному середовищі (QA-target-stage8AW1.log). Нова інтеграція LocalAdmin не скомпільована на цільовій платформі; не перевірені RAM/IRAM/TLS, реальний RSSI та затримки. Hardware gate 0. Нових firmware.bin або littlefs.bin немає.

## Wi-Fi migration

- Виробник документує Firmware Upgrade у заводській Web Console: https://github.com/GeekMagicClock/smalltv-ultra
- Стороння документація описує обмежений OTA slot Ultra-V9.0.50 та проміжний loader: https://varinthac.github.io/MiniTV/getting-started/flashing/ . Це не підтвердження для конкретного пристрою.
- Read-only discovery: визначити поточну IPv4 за екраном/вебпанеллю або DHCP leases роутера; GET /v.json (опис сторонньої спільноти https://github.com/yaniv-golan/smalltv-ultra-skill/blob/main/skills/geekmagic-smalltv-ultra/references/alternative-firmware-guide.md), переглянути Firmware Upgrade без вибору/надсилання файлу. Ніяких POST, OTA, reset чи зміни налаштувань.
- Після підтвердження моделі та версії дослідити розмітку й допустимий розмір першого OTA, механізм відновлення, provisioning Wi-Fi/LittleFS і підписані оновлення. Не використовувати сторонній loader як готове рішення; офіційний update-файл не є повною копією Flash. Нинішній build із GD_VERIFIED_HARDWARE=0 навіть не запускає Wi-Fi. Не прошивати його.
- Повітряна тривога зберігає пріоритет; майбутні OTA-операції мають бути сумісні з цією вимогою, а не блокувати моніторинг непомітно.
