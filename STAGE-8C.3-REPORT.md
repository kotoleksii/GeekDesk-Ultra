# Stage 8C.3 — Wi-Fi-only installation session (SOURCE NOT APPROVED)

База: Stage 8C.2, Mac build revision 7 (623504 Б Unified; 284192 Б Loader; DIO/4 MiB/40 MHz). Користувач обрав Wi-Fi без UART. Це обмеження не усуває ризик втрати пристрою. Фактичний заводський ZIP перевірено офлайн; його файл 505200 Б, SHA-256 a40e79eb3ff557acb8e55c7114faa8e64c82974030a54328ffc21adb75c9d32e. Розмітка 4M3M і OTA 540672 Б залишаються оцінками. На фізичний пристрій жодного запиту не надсилали.

## Що змінилося

- `InstallSession.h`: послідовний протокол із фіксованими блоками 4096 Б, точним LE offset, переходом App→Filesystem→Staged→Prepared. Перед початком — повторне читання кандидатної заводської FS та порівняння SHA-256 з переданим приватним відбитком копії. Сторонній/пошкоджений payload, дубль блока, неправильна довжина, обрив, відмова backend або пошкодження readback блокують активацію. Повторна перевірка app staging і FS target перед arm. Пін app/FS — існуючий локально підписаний paired manifest, перевірений хостом при збірці.
- Restore session: незалежна підготовка pinned vendor image у 0x84000–0x100000 (540672–1048576; 507904 Б із секторним вирівнюванням). Після перевірки образу — послідовне відновлення старої FS 0x100000–0x3FA000, readback SHA-256, окрема пропозиція активації. Захищені поточний Loader і SDK-область. Після невдалої сесії можна почати restore, якщо Loader ще виконується. Доказ справжності FS залежить від збереженої користувачем першої подвійної копії; після reboot Loader не має durable journal та не може самостійно визначити, що FS вже змінено. Не повторювати backup після початку міграції. Це не повний factory dump і не rollback після активації.
- `HttpAdmission.h`, `main.cpp`: шість авторизованих POST маршрутів install-begin, restore-begin, install-block, install-prepare, install-activate, install-abort; встановлені суворі розміри request body. HTTP у приватному WPA2 AP, не TLS. Поточний кандидат завжди відповідає BLOCKED на всі шість маршрутів. Read-only factory export, /status і dry-run verification збережено.
- `EspInstallerBackend.h`: діапазони запису окремі для інсталяції та повернення до заводського стану; геометрія, physical/configured Flash, DIO, linker, межі секторів і повторне читання. Незмінний gate 0 (const volatile, без setter) залишає код доступним компілятору/лінкеру для оцінки розміру; `#error` не дозволяє збірку зі значенням 1. `armCopy`: SDK `eboot_command_write`, RTC readback, очищення команди при невідповідності, окремий reset тільки після успішної підготовки. Порівняно з референсним Arduino Core 3.1.2: https://raw.githubusercontent.com/esp8266/Arduino/3.1.2/bootloaders/eboot/eboot_command.c та https://raw.githubusercontent.com/esp8266/Arduino/3.1.2/cores/esp8266/Updater.cpp. Реальний eboot raw copy не є атомарним A/B rollback.
- `tools/prepare_wifi_session.py`: локальна перевірка build report, фактичних файлів, хешів admission, структури, заводського ZIP і, якщо доступні, двох приватних post-Loader копій. Генерація послідовності блокових запитів лише для офлайн rehearsal; активація не входить у цю послідовність. Немає мережевого sender/browser installer. Це свідомий незавершений компонент, не готовий інсталяційний продукт. `tools/build_wifi_only.py` — новий build-only gate із поточною Release Authority. Не ініціалізувати ключ повторно.
- Не змінено GPIO, hardware gate, дизайн, обробку тривог, persistent provisioning, Recovery/OTA логіку. Штатний runtime залишається вимкненим. Додаткові статичні буфери потребують target RAM/heap/stack і timing перевірок; під час довгих операцій SDK не гарантує дедлайн HTTP. Ризик перерваної активації залишається.

## QA

- Loader: Native та UBSan по 1172 перевірки (22 policy + 879 admission + 34 deployment + 170 installer + 67 session). Restore tested із фактичним vendor .bin та симульованою FS; не з дампом пристрою. Тести перевіряють, що vendor pin неправильного образу відхиляється, змінені дані не активуються, повтор блока не просуває сесію, restore після abort проходить, пошкодження після prepare відхиляється. Не було реального RTC/eboot або SDK Flash test.
- Main Native/UBSan по 563, Python main 49/49, Python tools 98/98 (окрім окремого patch test і live probe). Target build-only attempt BLOCKED_TOOLCHAIN (PlatformIO відсутній), тому точний розмір і RAM нового Loader невідомі. Patch test не повторено через відсутність Core; browser/live та окремі Recovery/OTA/Provisioning suites не запускалися.
- Заводський ZIP PASS. Приватні образи, ключі, заводський .bin та дампи до архіву не включено.

## Наступна дія на MacBook

У корені розпакованого Stage 8C.3 (заводський ZIP окремо у Downloads):

```sh
source ~/.geekdesk-env/bin/activate
python3 tools/build_wifi_only.py --factory-zip "$HOME/Downloads/FW-Smalltv-Ultra-V9.0.50.zip"
```

Очікуваний gate `WIFI_ONLY_SESSION_BUILD_PASS`, stage 8C.3, install_session.write_gate=IMMUTABLE_ZERO; це лише build/structure. Очікувана ревізія 8 за відсутності інших збірок. Надіслати JSON, не приватну директорію. Не завантажувати цей заблокований Loader. Після цільової компіляції потрібно окремо визначити, чи користувач приймає незворотний ризик першого OTA без незалежного відновлення, і завершити host transport та реальні обмеження authorizing build. Не стверджувати, що Wi-Fi гарантує recovery. Без першого OTA фізичні властивості та OTA limit залишаються невиміряними; поточний цикл реалізації виконано частково.
