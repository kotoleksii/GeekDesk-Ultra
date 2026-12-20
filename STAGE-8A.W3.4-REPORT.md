# Stage 8A.W3.4 — Wireless Deployment Dry-Run (2026-12-04)

Статус SOURCE NOT APPROVED. GD_LOADER_WRITE_ENABLED=0, GD_VERIFIED_HARDWARE=0. Встановлення, Flash write, OTA activation та реальне wireless deployment заблоковані. Не завантажувати кандидата через factory UI.

## Реалізація

- Manifest v2 локально підписує єдину пару точних образів application та LittleFS. Перевірка RSA на Mac, на ESP8266 — окремі SHA-256 pins. Старий standalone manifest v1 лишено для локальних тестів сумісності; W3.4 pipeline вимагає v2. FS exact size 1024000 bytes; build readback попереднього процесу збережено. Не незалежна release authority або vendor signature.
- Loader додає авторизований POST /verify-fs, raw octet-stream, точно 1024000 bytes; streaming SHA-256 без E9 (тільки firmware має E9). Дані відкидаються; жодного запису. /status показує candidate_staging_fits за фактичними SDK facts, не підтвердження layout/recovery. Ті самі 30 s read / 3 s idle limits, throughput не виміряно. HTTP без TLS через приватний AP. Немає браузерного uploader.
- DeploymentPolicy: розрахунок candidate 4m1m geometry і sector alignment, окремі неперекривні app/FS staging ranges, перевірка спільної reported capacity, виключення EEPROM/RF/Wi-Fi sectors. Це проектована геометрія, не існуюча реалізація SDK staging двох образів. Не використовувати SDK Update послідовно для двох образів без окремого аналізу адрес: atomic FS та application можуть використовувати одну область. Firmware staging починається з FS_START - round(app), FS staging безпосередньо перед ним.
- tools/deployment_sim.py — RAM-only host simulation, перевіряє pair digest, staging readback, порядок FS before application, втрату живлення на межах вибраних секторів і цілісність loader/службових областей. Симуляція не моделює SDK, RTC state, torn write всередині сектора, boot, watchdog, persistence state або справжню Flash. Копіювання application може знищити Loader; навіть повне копіювання не підтверджує завантаження. Фізичний writer не реалізовано навмисно.
- Main src/include/web/assets/platformio.ini і build-candidate.sh не змінено. Main setup все ще повертається до Wi-Fi initialization, якщо hardware gate 0. Перед реальним migration потрібен boot/recovery path із доступним Wi-Fi і без небезпечних GPIO, підтверджені фізична карта/backup/recovery та factory OTA compatibility. Немає підстав пропонувати цей diagnostic build для встановлення.

## Геометрія і підтверджений W3.3 Mac build

W3.3 JSON користувача: loader 282448 B, резерв 24752 B; application 568608 B; LittleFS 1024000 B. Для цих розмірів candidate layout: loader [0,282624), FS staging [1552384,2576384), application staging [2576384,3145728), FS target [3145728,4169728) (0x3FA000). EEPROM 0x3FB000; RF 0x3FC000. Ці адреси описують лише linker profile, не factory flash map. W3.4 size ще невідомий.

Arduino Core 3.1.2 reference: https://github.com/esp8266/Arduino/blob/3.1.2/cores/esp8266/Updater.cpp ; https://github.com/esp8266/Arduino/blob/3.1.2/tools/sdk/ld/eagle.flash.4m1m.ld ; https://github.com/esp8266/Arduino/blob/3.1.2/bootloaders/eboot/eboot.c . За замовчуванням U_FS пише до FS_start; ATOMIC_FS_UPDATE використовує staging. Eboot копіює сектори до активної області; rollback не гарантовано.

## QA

133 C++11 checks та 133 UBSan (22 policy + 77 admission + 34 deployment; OpenSSL host adapter); 14 signing/build pipeline Python, 8 RAM simulation, 12 build gate, 49 main Python, 1 config. Target compile: BLOCKED_TOOLCHAIN у поточному середовищі; не створено firmware.bin. Не запускали новий main Native/UBSan, main code незмінний. Перевірки не є апаратними.

## Наступна дія

На Mac в корені W3.4, з активованим PlatformIO 6.1.18:

```sh
source ~/.geekdesk-env/bin/activate
python3 tools/build_wifi_admission.py
```

Надіслати тільки JSON stdout. `DEPLOYMENT_DRY_RUN_BUILD_PASS` означає build-only, не installation approval. Приватний workspace і Loader binary не поширювати. Фізичний GeekMagic не оновлювати. Після компіляції — рішення щодо незалежного recovery і доступного boot/provisioning перед реальним writer. Без цих доказів безпечна Wi-Fi-only міграція не гарантована.
