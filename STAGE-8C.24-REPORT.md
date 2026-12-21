# Stage 8C.24 — видимий знак коледжу й доступна діагностика

**Статус: SOURCE CANDIDATE / TARGET BUILD BLOCKED / NOT APPROVED FOR INSTALL.** Плата не читалася й не записувалася; `GD_VERIFIED_HARDWARE=0`.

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

## Блокер і межі

`./build-candidate.sh` зупинився до компіляції з `BLOCKED: install PlatformIO Core locally before compiling.` У PATH немає `pio`, Python-модуля PlatformIO немає, а локальний `.pio/platformio-core` не містить CLI. Через це Stage 8C.24 target firmware та LittleFS image **не зібрані**, а цільове розміщення нового asset, target memory/Flash metrics і filesystem readback не підтверджені. Не підмінювати ці результати старим C23 бінарником.

Зміни не впливають на Alerts.in.ua, погодні дані, TLS, частоту мережевих запитів або політику відбою. Синхронний `HTTPClient::GET()` залишається блокувальним транспортом; швидкодію мережевого шляху ця стадія не змінює. Повноекранні картки лишаються по 10 с у рівному 200-секундному циклі; розклад і новий preview ще не перевірені на фізичній платі/браузері. C24 не встановлено.
