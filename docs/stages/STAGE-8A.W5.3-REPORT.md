# Stage 8A.W5.3 — Wireless Installer Core

**SOURCE NOT APPROVED. Installation BLOCKED.** Основа: W5.2, наданий користувачем Mac build `RELEASE_AUTHORITY_BUILD_PASS`, Unified 578496 Б, Normal 570288 Б, Loader 282928 Б, LittleFS 1024000 Б. Authority `LOCAL_PERSISTENT`, revision 2, fingerprint `197932f3e0da47b0e3b0eaed9ffca3c81b7f9c5370892d31470d8188d6246021`. Нову W5.3 цільову збірку не виконано: toolchain відсутній.

## Реалізовано

- `migration-loader/include/InstallerCore.h`: послідовний fail-closed контролер підготовки двох pin-образів, секторний буфер 4096 Б (виділяється викликачем поза малим ESP8266 стеком), довільні фрагменти вхідного потоку, точна довжина, E9 для app, padding FF, перевірка SHA-256 повторним читанням записаних областей. Після помилки транзакція незворотно FAILED; новий екземпляр потрібен для повторної спроби. Перед копіюванням LittleFS перевіряються обидва staging-образи; перед `CopyProposal` повторно перевіряються обидва staging та цільова FS. Перевіряється і FF-padding, оскільки eboot копіює цілі сектори. Контролер не пише в область Loader або службову область. Пропозиція активації — лише дані (source, destination, exact bytes), не RTC-команда та не reboot.
- `EspInstallerBackend.h`: адаптер ESP8266 SDK з секторними erase/write, вирівняним read, обмеженням дозволених областей, повторним обчисленням плану за SDK facts і linker geometry; захист `GD_LOADER_WRITE_ENABLED=0` жорсткий (інше значення спричиняє помилку компіляції). SDK-методи мають типізовані виклики, але фізична авторизація завжди false у цій редакції. Шаблон явно інстанційовано у target TU для майбутньої компіляції; недоступний код може бути усунутий linker. Не підключено HTTP write routes, RTC activation, reboot; `/verify` і `/verify-fs` залишаються RAM-only.
- Loader status W5.3 додає `flash_chip_id`, `flash_mode`, `linker_matches_candidate` (перевірка **конфігурації поточного Loader**, не заводської розмітки). Recovery status оновлено до W5.3; функціональні компоненти Normal не змінено.
- `tools/build_wifi_installation.py`: використовує вже існуючу Release Authority (не підтримує reinitialize), резервує наступну ревізію, виконує попередній build-only pipeline, повторно перевіряє SHA-256 усіх трьох файлів, додає `wireless_installer` із заголовками firmware та Loader і обчисленою розміткою 4M1M. Невідповідність mode/size/frequency або непідтримуваний заголовок позначено `BLOCKED_HEADER_MISMATCH_OR_UNSUPPORTED`, навіть коли `INSTALLER_CORE_BUILD_PASS` (компіляція, не сумісність). Невідповідність хешів/розмірів блокує build gate. У Loader явно DOUT; основна прошивка має board default. Не змінюємо flash mode без фактичного заголовка та підтвердження фізичної плати.

## Джерела SDK та межі

Arduino Core 3.1.2: [Updater.cpp](https://github.com/esp8266/Arduino/blob/3.1.2/cores/esp8266/Updater.cpp), [Esp.h](https://github.com/esp8266/Arduino/blob/3.1.2/cores/esp8266/Esp.h), [flash_hal.h](https://github.com/esp8266/Arduino/blob/3.1.2/cores/esp8266/flash_hal.h), [4m1m linker](https://github.com/esp8266/Arduino/blob/3.1.2/tools/sdk/ld/eagle.flash.4m1m.ld), [eboot.c](https://github.com/esp8266/Arduino/blob/3.1.2/bootloaders/eboot/eboot.c). Стандартний U_FLASH підготовлюється перед FS; U_FS за default пише FS напряму. Eboot копіює повні сектори, автоматичний readback copy у його коді вимкнено; втручання у сектор 0/активний application при перериванні може знищити можливість boot. Не ставимо RTC-команду та не перезавантажуємо пристрій. Копіювання LittleFS також не атомарне; помилка може залишити її неповною. Усі поточні гарантії — на рівні host моделі. Пропозиція commit сама по собі не є дозволом активації. Немає стійкого до power loss rollback, повного парсера ESP8266 image, перевіреного recovery або підтвердженої заводської OTA-місткості.

## QA

- 170/170 нових C++11 installer checks, 170/170 UBSan, зокрема unaligned image, 513-байтові фрагменти, exact length, padding, silent corruption, частковий запис, переривання staging/FS copy, пошкодження між фазами, read failure, відкликання авторизації, відхилення повторного commit. Реальний SHA-256 через OpenSSL на хості, Flash — вектор у RAM. 133/133 попередніх Loader checks у кожному режимі. `QA-installer-stage8AW53.log`.
- 9/9 нових Python тестів заголовків, розмітки, повторного хешування та відсутності резервування ревізії при заблокованому toolchain. `QA-build-installer-stage8AW53.log`.
- Native/UBSan main PASS, Unified 84/84, Boot Health 109/109, Recovery Policy 60/60, fake adapter 52/52, Provisioning 740/740, OTA 972/972 на профіль і режим, Release floors 972/972 на кожну з трьох конфігурацій та режимів, Python main 49/49, Python tools 76/76 (standalone Core patch не включено через відсутній pinned Core). Логи `QA-*stage8AW53.log`.
- `python3 tools/build_wifi_installation.py` повернув `BLOCKED_TOOLCHAIN`; не створено target binary, ESP8266 adapter не перевірено на цільовому компіляторі або фізичній платі. No physical I/O.

## macOS (build-only)

У корені нового архіву:

```sh
source ~/.geekdesk-env/bin/activate
python3 tools/build_wifi_installation.py
```

Очікуваний статус `INSTALLER_CORE_BUILD_PASS`; надсилати лише JSON. Порівняти fingerprint з W5.2 і ревізію (>2; за відсутності проміжних резервувань очікується 3), `wireless_installer.header_check`, бюджет Loader. Не повторювати `--init-authority`, не надсилати приватні каталоги, ключі чи бінарники. Команда тільки збирає, жодних upload/write/OTA.

## Наступний рубіж

Не розширювати dry-run до фізичного запису без підтвердження незалежного відновлення/backup і сумісності. Потрібно зіставити реальні заголовки, визначити заводський OTA limit і перевірити boot/Flash layout на безпечному стенді; інтеграція мережевого write transport та eboot commit — окремий етап після цього. Залишаються target persistent Wi-Fi, runtime recovery, Normal hardware gate і повноцінний OTA. Не трактувати host або build PASS як апаратне приймання.
