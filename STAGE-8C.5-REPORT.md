# Stage 8C.5 — Wi-Fi First Installation Candidate (SOURCE, NOT APPROVED)

База: Stage 8C.4, HOST_CLIENT_PASS на MacBook, релізна ревізія 8. Фізичний GeekMagic SmallTV-Ultra Ultra-V9.0.50 не змінювався. Сценарій Wi-Fi only; UART не вимагається для цього сценарію, але незалежного відновлення немає. Поточний архів — вихідний код, не бінарник для `/update`.

## Критичне рішення

Ревізія 8 не підходить для фактичного завершення міграції: Unified Recovery має тільки dry-run перевірку підпису, тому після заміни Loader не може встановити наступний реліз. Замість повторного використання ревізії 8 створено новий приватний профіль із підписаним firmware-only OTA. Потрібна нова повна локальна компіляція й наступна ревізія (очікується 9, якщо не було інших збірок). Ключ Release Authority не змінювати й не ініціалізувати повторно. Публічні профілі зберігають заборону запису, `GD_VERIFIED_HARDWARE=0`; приватні профілі генеруються лише в локальному workspace.

## Migration Loader

- Приватний 8C.5 profile: `GD_LOADER_WRITE_ENABLED=1` лише разом із `GD_LOADER_FIRST_INSTALL=1`; публічний `platformio.ini` лишається gate=0. SDK backend отримує право I/O лише в межах авторизованого сесійного запиту. Перевіряються фактична/налаштована Flash 4 MiB, DIO, linker 4M1M, розміри, межі staging, конфігурація Flash; поріг heap для початку сесії — 12000 Б (консервативний вибір, не вимір на платі).
- Приватна точка доступу `GeekDesk-Setup`, фіксована 192.168.4.1, без запису налаштувань Wi-Fi; повторні спроби запуску AP кожні 2 с при відмові. AP і heap не перевірено на фізичному пристрої.
- Сесія install потребує SHA-256 поточної старої FS, рівного SHA-256 двох експортів. Секторні записи, FF-padding, перевірка обох образів і повторна перевірка перед eboot. Restore — лише pinned заводський бінарник плюс збережена post-Loader FS. Після активації команда RTC озброєна, повторні сесії заборонені до reboot. Відновлення через Loader доступне лише поки він працездатний і не замінений Unified.
- Статус відокремлює `NOT_APPROVED` і `PRIVATE_REQUEST_SCOPED` від старого `SESSION_COMPILE_ONLY`. Поле `write_enabled:false` означає, що поза авторизованим запитом I/O заблоковано, а не що приватний кандидат не здатний записувати.

## Подальше OTA у Unified Recovery

- Приватний `GD_OTA_WRITE_ENABLED=1` генерується лише під час нового локального build із постійною RSA-2048 release authority. GDO1 role 2, ревізія строго більша за embedded floor, перевірка підпису до першого erase. Публічний `OtaLocal.h` залишається `GD_OTA_VERIFY=0`.
- `OtaStage.h` / `OtaStageEsp.h`: секторний запис лише у вільну область перед LittleFS, без зміни активного sketch чи FS; перевіряються DIO/4MiB/40MHz headers, збіг першого eboot-сектора із поточним, межі, SHA-256 вхідних даних та readback/padding. Повторний readback перед активацією. Окремі authenticated `/ota-stage`, `/ota-activate`, `/ota-abort`. Заздалегідь перевірений GDO1 не дає дозволу на автоматичну активацію. Немає незалежного rollback; eboot copy не атомарний у разі втрати живлення.
- У приватному профілі підписане OTA дозволено після стабільного AP та валідного RTC, навіть у Safe Mode; звичайний Wi-Fi trial у Safe Mode залишається заблокованим. Перший warm boot після Loader може потрапити в Safe Mode. Наступні firmware-only оновлення не змінюють LittleFS; вони потребуватимуть сумісності з установленою FS. Хостовий клієнт для майбутніх Recovery OTA окремо не завершено; реалізовано цільовий протокол та read-only `recovery-check`. Це не обіцянка повного відновлення після пошкодження bootloader або Wi-Fi.

## Хостовий клієнт

`tools/first_install.py`:
- `build`: перевіряє оригінальний ZIP, використовує існуючу release authority, створює нову приватну збірку Unified, public normal, Loader і LittleFS; не звертається до пристрою. Очікується `FIRST_INSTALL_BUILD_PASS`, але результат компіляції сам по собі не дозвіл на OTA.
- `factory-ready`: повторна перевірка локальних підписів та образів, GET `/v.json`, `/space.json`, `/update` і наявність multipart firmware form; не виконує POST. Перший OTA Loader буде окремою ручною дією тільки після цільового build та окремого рішення про ризик.
- `loader-check`: після фізичного Loader перевіряє фактичні Flash facts, chip ID, sketch bytes, heap, pin обох образів. `backup`: двічі зчитує 191 блок і зберігає приватну копію з provenance. Це не повний backup перед першим OTA. Не створювати нові «заводські» копії після першого запису, навіть якщо Loader перезавантажився.
- `install-stage` / `restore-stage`: явний `--backup-dir`, перевірка обох копій і provenance, прихований admission key, окремі текстові підтвердження ризику та запису; local write-attempted record створюється перед передаванням. Немає автоматичного retry. `activate`: вимагає local prepared marker, правильний phase/mode, повторну перевірку копій та явне підтвердження; local marker споживається до запиту. Втрата ACK — невідомий результат, не повторювати команду. `recovery-check`: перевірка приватного Unified Recovery і нового OTA writer після reboot.
- HTTP у приватній AP, не TLS. Status/chip ID/розмір/pin не є криптографічною атестацією; ключі й backup не надсилати в чат. Приватні файли генеруються з локальними правами. Перший OTA не автоматизовано; CLI не має factory POST.

## QA (виконано тут)

- Loader: 1172 попередніх перевірок у кожному режимі Native/UBSan, плюс 12 (locked) і 24 (private) перевірок реального SDK-адаптера на host stub у кожному режимі. Компіляція write-профілю без окремого прапорця відхилена.
- Main Native/UBSan: PASS; Recovery/Boot Health 221/221; Unified policy 84/84; попередній dry-run OTA 972/972 для кожної ролі у Native/UBSan. Новий Recovery writer: 73/73 у Native і UBSan з реальними тестовими RSA-підписами та симуляцією Flash/RTC. Перевірено неправильну authority/revision/key, layout/heap, невідповідний eboot, пошкодження даних/readback, окрему активацію, відмову RTC, Safe Mode. Не випробування SDK на ESP8266.
- Tools: 119 тестів PASS (11 нових першого встановлення), включно з loopback install/restore, 382 read blocks, provenance, забороною повтору після втрати ACK. Live UkraineAlarm і standalone Core patch виключено. Додатково повний build-flow з фактичним заводським ZIP, тимчасовою RSA authority і синтетичними результатами компіляції — PASS. Не використано приватні бінарники MacBook.
- Цільовий Xtensa build: BLOCKED_TOOLCHAIN, PlatformIO відсутній. Реальна Flash, фізична OTA capacity, heap, AP, eboot, boot runtime не перевірені. Розміри 8C.5 визначаться лише після реальної компіляції. Жодної команди до фізичного пристрою не виконано.

## Зараз виконати лише на MacBook

Розпакувати новий архів 8C.5 в окремий каталог, відкрити Terminal у його корені; оригінальний ZIP лишити в Downloads. Виконати:

```sh
source ~/.geekdesk-env/bin/activate
python3 tools/first_install.py build --factory-zip "$HOME/Downloads/FW-Smalltv-Ultra-V9.0.50.zip"
```

Надіслати JSON, очікуваний `build_gate: FIRST_INSTALL_BUILD_PASS`. Не надсилати private workspace, ключі або бінарники. Не натискати Update на GeekMagic до перевірки нового build report. Ризик першого OTA без незалежного backup/recovery залишається; нормальний дисплейний режим не ввімкнено. Перший запуск має перевірити Loader та Recovery, а не повну роботу годинника. Жодна з попередніх ревізій не є рекомендованим кандидатом першого встановлення.
