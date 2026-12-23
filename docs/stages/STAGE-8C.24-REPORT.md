# Stage 8C.24 — видимий знак коледжу й доступна діагностика

**Статус: SOURCE CANDIDATE / TARGET BUILD PASS / NOT APPROVED FOR INSTALL.** Плата не читалася й не записувалася; `GD_VERIFIED_HARDWARE=0`.

## Зміни

- Підпис коледжу на Головній збільшено з 22 до 32 px, залишивши годинник головним елементом. Native fixture підтверджує щонайменше 150 суцільно-золотих пікселів знака.
- Поточний повноекранний знак з `CollegeLogoRenderer` додано до read-only перегляду LocalAdmin. Він показується як автоматична періодична заставка, а не як постійний екран, який можна обрати в налаштуваннях. PNG проходить через наявний HTTPS і перевірку локальної підмережі.
- `DiagnosticsPage` тепер наслідує світлу/темну системну палітру, збільшує основний текст до 16 px і кнопку до 44 px, використовує семантичні `<dl>/<dt>/<dd>`, `aria-busy`, polite status, high-contrast і forced-colors стилі.
- `tools/render_display_gallery.py` більше не потребує Pillow: читає P6 PPM і створює PNG/галереї стандартною бібліотекою Python. Перегенеровано PNG і контактні аркуші з fixture-рендерів.

## Перевірки

- `python3 tools/render_display_gallery.py`: **557/557 native C++11 перевірок пройшли**. Додані візуальні твердження: знак на Головній помітний, повноекранний знак займає щонайменше 168×168 px (≈70% сторони дисплея).
- `./run-ubsan-tests.sh`: **557/557** пройшли без діагностованої помилки.
- `PYTHONPATH=. python3 tests/test_render_display_gallery.py`: **3/3**.
- `PYTHONPATH=. python3 tests/test_prepare_littlefs.py`: **3/3**; allowlist staging містить 11 публічних файлів, включно з новим `college-logo.png` і CA bundle. Це перевіряє копіювання файлів, не LittleFS image readback.
- Node `--check` успішно перевірив JavaScript `web/index.html` і вбудованої сторінки діагностики.
- PNG повноекранного знака отриманий з нативного рендера: точна золота область 172×172 px на 240×240 полотні.
- ESP8266 build-only пройшов на PlatformIO Core 6.2.0, espressif8266 4.2.1 та Arduino Core 3.1.2. Підготовка й пакети PlatformIO залишились у `.pio` проєкту.
- `build-candidate.sh` автоматично знаходить `.pio/venv/bin/pio`; helper ізолює пакети у `.pio/platformio-core` і готує чистий локальний кеш, якщо global package cache відсутній. `python3 tests/test_prepare_isolated_platformio.py`: **2/2**; build повторно пройшов без `PIO` override.
- Firmware: **635 360 Б**, SHA-256 `684b3c98d24757cbafaff3ff728f787293986116eb0f921a5ede59e73fe51f48`.
- OTA application slot: **631 211 / 1 044 464 Б** (60.4%; 413 253 Б вільно). IRAM: **28 915 / 32 768 Б** (3 853 Б вільно). Static DRAM: **45 456 / 81 920 Б** (55.5%).
- LittleFS: **1 024 000 / 1 024 000 Б**; readback усіх **11 файлів пройшов**. У ресурсах 167 CA roots (190 264 Б). Останній image SHA-256 `1bfb917ff7916db9a2df1aea2f609b75448bf6a8d27a4b7eefc3a7321c69e9ca`; повний image hash містить wall-clock timestamp кореня LittleFS і закономірно змінюється між збірками. Самі staged payload файли мають нормалізовані timestamps і перевірені byte-for-byte.
- Source ZIP містить лише поточні вихідні файли та перевірний manifest; старі ZIP sidecar-и й сирі `QA-*.log` до нього більше не потрапляють.

## Блокер і межі

Початково збірка була заблокована відсутнім PlatformIO. Інструмент встановлено у проєктний `.pio/venv`, а залежності зібрано в ізольований `.pio/platformio-core`; `./build-candidate.sh` завершив firmware, `size`, LittleFS і 11/11 readback без використання C23 бінарника. Жодна команда запису на пристрій не запускалась.

Зміни не впливають на Alerts.in.ua, погодні дані, TLS, частоту мережевих запитів або політику відбою. Синхронний `HTTPClient::GET()` залишається блокувальним транспортом; швидкодію мережевого шляху ця стадія не змінює. Повноекранні картки лишаються по 10 с у рівному 200-секундному циклі; розклад, preview у браузері та фізичний рендер не перевірені на платі. C24 не встановлено. Збірка й LittleFS readback підтверджують вихідний candidate, але не підтверджують TFT CS, реальну Flash-розмітку, надійність відновлення, watchdog або тривалу роботу.
