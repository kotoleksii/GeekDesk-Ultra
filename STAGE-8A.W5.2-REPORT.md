# Stage 8A.W5.2 — Persistent Release Authority

**SOURCE NOT APPROVED. Installation BLOCKED.** Основа: W5.1, звіт користувача `evidence/w51-macos-build-report.json` (`UNIFIED_BUILD_PASS`, 578480 Б Unified, 570288 Б Normal, 282928 Б Loader, target NOT_RUN). Новий W5.2 не компільовано для ESP8266 у цьому середовищі.

## Реалізовано

- `tools/release_authority.py`: локальна RSA-2048/65537 authority, створення лише за явного `--init-authority`. Повторна ініціалізація відхиляється. Ключ і стан у `~/.geekdesk-release-authority-v1`, каталог 0700, файли 0600; перевірка власника, типу, mode bits та кількості hard links. Публічний ключ повторно виводиться з приватного і звіряється з наявним PEM та fingerprint у state. Перевіряється canonical DER модуль/експонента. Приватний ключ не копіюється до робочих каталогів і не друкується.
- Ревізія — unsigned 32-bit, перша 2 (попередня тестова policy floor 1). `flock` серіалізує весь build pipeline. Резервування перед компіляцією, запис state через temporary file, fsync, atomic replace та fsync directory; за будь-якої відмови збірки номер не перевикористовується, якщо локальне сховище зберегло стан. Missing/corrupt state, key mismatch, небезпечні permissions, зайнятий lock, вичерпання ревізій блокують збірку. Не є захистом від зловмисника з доступом до облікового запису чи від відновлення старого коректного state з backup.
- `OtaBearSSL.h` та `RecoveryCore.h`: у приватний release image вбудовано `GD_OTA_REVISION_FLOOR` = власна ревізія прошивки, GDO1 приймає лише підписаний образ з вищою ревізією й коректною роллю. Попередній тестовий режим без macro зберігає floor 1 для історичних host-тестів. Status API показує floor (0 якщо OTA disabled) і W5.2. Підпис перевіряється над manifest, SHA-256 — над образом; фізична activation відсутня.
- `tools/build_wifi_release.py`: окремий build-only entry point. Спочатку public Normal контроль, потім private Unified з release header. Один зарезервований номер підписує один GDO1 image; той самий локальний ключ підписує парний manifest firmware/LittleFS. Loader pin-ить обидва образи. GDO1 не оновлює LittleFS. Публічний `OtaLocal.h` лишився disabled, hardware gate 0. У звіті `release_authority.reserved_revision`, `ota_verification.release_revision`, `revision_floor`, `public_key_pem_sha256`, `target_verification=NOT_RUN`. Ключ довіри стабільний, але AP/auth ключі все ще генеруються на кожну збірку.

## QA цього етапу

- 13 нових Python тестів: стабільність ключа, дві послідовні ревізії, підпис і повторна верифікація, невдала збірка споживає ревізію, lock, заборона reinitialize, missing key/state, corruption, fingerprint/key mismatch, permissions/symlink, revision exhaustion, mock pipeline і role gate. `QA-release-authority-stage8AW52.log`.
- `run-release-tests.sh`: 972 перевірки для floor 2 / приймання 3, floor 3 / приймання 4, floor 3 / відхилення старої ревізії 2, кожен Native і UBSan. Разом 5832 assertions (повторні тести, не унікальні сценарії); signed equal, older, next, foreign key, wrong role, tampered and truncated. OpenSSL host bridge, не виконання BearSSL на ESP8266. `QA-release-ota-stage8AW52.log`.
- Python 67/67 tools (включно з 13 новими), 49/49 main. Discovery окремо зафіксував BLOCKED для `test_patch_esp8266_core.py`: немає pinned Core, тому цей standalone test не входить до 67. Native/UBSan main PASS, Unified 84, Boot 109, Recovery policy 60, fake adapter 52, provisioning 740, Loader 133 у кожному режимі, OTA regression 972 на роль і режим. Див. `QA-*stage8AW52.log`.
- `python3 tools/build_wifi_release.py` реально повернув `BLOCKED_TOOLCHAIN` (PlatformIO відсутній). Не створено target binaries; жодних операцій на пристрої не виконано.

## macOS: перший запуск і подальші збірки

Розпакувати W5.2 і виконати в корені:

```sh
source ~/.geekdesk-env/bin/activate
python3 tools/build_wifi_release.py --init-authority
```

Очікуваний `RELEASE_AUTHORITY_BUILD_PASS`; надіслати лише JSON. Якщо перша збірка не завершилась, але authority вже створено, повторювати без `--init-authority`:

```sh
python3 tools/build_wifi_release.py
```

Для перевірки міжрелізної стабільності — дві успішні збірки: fingerprint однаковий, `reserved_revision` зростає, floor дорівнює підписаній ревізії. Не намагатися замінити наявний ключ або видалити каталог при помилці. Не надсилати ключ, state, private build directory, derived firmware, envelopes або логи з секретами. Зберігати захищену локальну резервну копію authority; не відновлювати старий лічильник ревізій поверх новішого. Приватний ключ unencrypted PEM; потрібні FileVault/шифроване резервне сховище; не копіювати у відкритий cloud sync. macOS/APFS durability та LibreSSL саме на Mac ще не перевірені.

## Межі та наступні кроки

Локальна authority не є vendor signature. Вбудований floor блокує старі/рівні GDO1 лише у запущеній довіреній прошивці; він не є апаратним anti-rollback, не захищає від старого завантажувача/запису Flash, не усуває ризик пошкодження eboot. Втрата ключа або старий state потребують окремої процедури відновлення; ротація ключів не реалізована. Підписання не доводить працездатність образу. Recovery тільки при boot, Normal hardware gated, Wi-Fi provisioning target read-only, Flash write=false. Перед будь-яким встановленням потрібні фізична карта Flash, factory backup або незалежно перевірений recovery шлях, визначення безпечного staging/activation, інтеграція збереження Wi-Fi, target QA. Ніяких upload/update/erase/write/OTA на пристрої.
