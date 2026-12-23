# Stage 8A.W5.4 — Wireless Installation Qualification (offline)

**SOURCE NOT APPROVED. Installation BLOCKED.** Основа W5.3. Звіт MacBook W5.3 підтвердив компіляцію Unified 578512 Б, Normal 570288 Б, Loader 283376 Б, LittleFS 1024000 Б. Unified mode 2 (DIO), Loader 3 (DOUT), обидва size 4 / frequency 0. Стабільний fingerprint Release Authority між ревізіями 2 і 3: `197932f3e0da47b0e3b0eaed9ffca3c81b7f9c5370892d31470d8188d6246021`. W5.3 header mismatch не був дозволом запису.

## Зміни
- В обох `platformio.ini` явно DOUT і 40000000L, linker 4m1m незмінний. Зміна до компіляції та підписання; не редагуємо заголовки готових підписаних бінарників. Це кандидатна політика, не фізичний доказ.
- `tools/esp8266_image.py`: офлайн-перевірка формату pinned Arduino Core 3.1.2: 2 сегменти eboot, AA padding до 4096, 5 сегментів application; точні заголовки, обмежені області адрес, неперетин, entry point, розмір, нульове вирівнювання, XOR, вбудований CRC-32 усієї пари з обнуленими CRC словами. Перевіряється IROM start 0x40201010. Не загальний парсер ESP8266/ESP32 і не доказ виконуваності коду.
- `tools/build_wifi_qualification.py`: старий pipeline з постійною authority, перевірка SHA-256 і розмірів усіх трьох BIN, попередня перевірка LittleFS, геометрії та header, нові структурні перевірки. Повна рівність перших 4096 Б усіх трьох кандидатних бінарників потрібна для `QUALIFICATION_BUILD_PASS`. Невідповідність блокує кваліфікацію, навіть якщо компіляція пройшла. Звіт окремо вказує physical_geometry NOT_VERIFIED, factory_ota_capacity UNKNOWN, independent_recovery NOT_VERIFIED, network_write_routes DISABLED. Помилки локального I/O не виводять приватні шляхи в новому структурному блоці.
- Stage у Loader і Recovery status оновлено. GPIO, InstallerCore, мережеві write routes, eboot commit, Flash gate і штатна логіка не змінені. Нового фізичного транспорту запису немає.

## QA
- 8/8 нових Python тестів (субтести: пошкодження CRC, size, headers, сегментів, padding; усічені й подовжені файли; перевірка відомого CRC вектора; валідні, але різні eboot сектори; fail-closed gate та відсутність резервування ревізії при відсутньому toolchain). Синтетичні образи, не фактичні нові ESP8266 файли. QA-qualification-stage8AW54.log.
- Python tools 84/84 (без окремого Core patch test), main 49/49; main Native та UBSan PASS; Loader 22 policy + 77 admission + 34 deployment + 170 installer, кожен Native/UBSan PASS; Recovery 60 + Boot Health 109 + adapter 52 у кожному режимі PASS. Інші старі набори (окремі OTA/Provisioning/Release C++) не повторювалися в цьому циклі.
- Локальний запуск нового build сценарію повернув BLOCKED_TOOLCHAIN. Немає нових BIN; фактичний DOUT заголовок, сумісність парсера з реальними бінарниками та їхній розмір перевіряються на MacBook. Патч Core тут не повторено. No device I/O.

## macOS — тільки компіляція

```sh
source ~/.geekdesk-env/bin/activate
python3 tools/build_wifi_qualification.py
```

Не запускати init-authority. Надсилати лише JSON. Очікується `QUALIFICATION_BUILD_PASS`, `header_check=MATCH_ONLY`, три `STRUCTURE_CHECK_PASS`, `eboot_sector_check=MATCH_ONLY`, незмінний fingerprint і ревізія >3. Якщо `BLOCKED_IMAGE_QUALIFICATION`, аналізувати reason; не обходити gate. Не надсилати приватні артефакти.

## Межа практичного встановлення
Виробник надає заводські файли [SmallTV-Ultra](https://github.com/GeekMagicClock/smalltv-ultra), а стороння документація [MiniTV](https://varinthac.github.io/MiniTV/getting-started/flashing/) описує двоетапний OTA саме для Ultra-V9.0.50. Це не гарантія сумісності нашого Loader або відновлення після переривання. Для закриття реального блокера потрібна незалежна перевірена процедура повернення (UART або інший доведений шлях), фактичні flash ID/layout та заводський OTA limit; без них не вмикаємо write routes або eboot commit. Паралельна розробка UX/дисплея може залишатися host-only без спроб встановлення. Не додавати чергові host gate як заміну апаратним даним.

Джерела формату: [Arduino Core 3.1.2 elf2bin](https://github.com/esp8266/Arduino/blob/3.1.2/tools/elf2bin.py), [linker](https://github.com/esp8266/Arduino/blob/3.1.2/tools/sdk/ld/eagle.flash.4m1m.ld), [common linker](https://github.com/esp8266/Arduino/blob/3.1.2/tools/sdk/ld/eagle.app.v6.common.ld.h), [PlatformIO builder](https://github.com/esp8266/Arduino/blob/3.1.2/tools/platformio-build.py), [eboot](https://github.com/esp8266/Arduino/blob/3.1.2/bootloaders/eboot/eboot.c).
