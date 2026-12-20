# HARDWARE-FACTS — Stage 8A.2

**Stage 8C.2 — поточний SOURCE NOT APPROVED (partial).** DIO / 4 MiB / 40 MHz, pinned offline factory ZIP, оцінка переходу 4M3M→4M1M, авторизований read-only post-Loader export кандидатної старої FS. Build-only `python3 tools/build_wireless_deployment.py --factory-zip PATH`. Target BLOCKED_TOOLCHAIN; physical write/activation та network write routes DISABLED. Повна передміграційна копія й незалежне відновлення відсутні. [Звіт](STAGE-8C.2-REPORT.md).

Дата перевірки: 2026-12-20. Стан: **MCU/Flash і мережеві сервіси частково перевірені; дисплей, restore і повна кваліфікація відкриті**.

| Параметр | Поточний вихідний кандидат | Фізичне спостереження | Статус |
| --- | --- | --- | --- |
| USB-пристрій | CP2102 USB-UART міст | `/dev/cu.usbserial-0001`; VID:PID 10C4:EA60 | Підтверджено |
| USB-UART міст, VID/PID, серійний номер | CP2102 | Міст видно на USB serial port; окремий серійний номер не записаний | Частково підтверджено |
| Serial port | `/dev/cu.usbserial-0001` | esptool chip_id/flash_id та пасивний serial capture працювали | Підтверджено |
| MCU | PlatformIO board profile esp12e; задуманий ESP8266 | `chip_id`: ESP8266EX | Підтверджено |
| Ревізія MCU | Не задана | CHIP ID підтвердив тип, stepping окремо не збережений | Частково підтверджено |
| MAC | Не задано | `chip_id` отримано; приватний MAC не дублюється в цьому звіті | Підтверджено, не записаний |
| JEDEC Flash ID / виробник | DIO / 4M1M профіль | `0xC4/0x6016` | Підтверджено |
| Фізичний Flash size | Build profile використовує 4M1M linker layout | `flash_id`: 4 MiB | Підтверджено |
| App/LittleFS розмітка | app slot 1,044,464 Б; LittleFS 1,024,000 Б | Дві повні Flash копії зчитані; відновлення не перевірено. Firmware-only запис за `0x000000` пройшов readback verify; LittleFS не переписувався | Геометрія за source profile; restore відкритий |
| Заводська Flash | Factory firmware очікується | Не читалася | Невідомо |
| LCD controller / геометрія | ST7789, 240×240 у build flags | Користувач повідомив, що після RESET бачить екран повітряної тривоги; геометрію/кольори незалежно не перевірено | Вихід на дисплей працює для alert view; повна візуальна перевірка відкрита |
| Логотип коледжу | Статична 120×120 маска; повний екран за розкладом, 28 px знак у вільному куті тривоги | Користувач підтвердив малий знак на активному alert view; full-screen режим блокує тривога | Перший апаратний рендер підтверджено; повна заставка ще не спостерігалась |
| TFT MOSI / SCLK | GPIO13 / GPIO14 у build flags | Не виміряні | Не підтверджено |
| TFT DC / RST | GPIO0 / GPIO2 у build flags | Не виміряні | Не підтверджено |
| TFT CS | `platformio.ini` задає GPIO15; ESPHome reference config опускає CS; інша reverse-engineering нотатка описує CS на GND | Користувач бачить alert screen; фізичний CS net не вимірювали | Вихід працює з поточним firmware; фізичний pin mapping лишається невідомим ([ESPHome config](https://github.com/esphome/devices.esphome.io/blob/main/src/docs/devices/geekmagic-ultra/config.yaml), [community config із GPIO15](https://github.com/yaniv-golan/smalltv-ultra-skill/blob/main/skills/geekmagic-smalltv-ultra/references/alternative-firmware-guide.md)) |
| Backlight | GPIO5; код ставить OUTPUT/HIGH, PWM 1 kHz, range 100, duty 100−brightness | Полярність, транзистор і вивід не перевірені | Не підтверджено |
| Hardware gate | Public source GD_VERIFIED_HARDWARE=0 | Gate=1 застосовано лише до приватного firmware під час користувацьки дозволеного запису; source повернуто до 0 | Public source лишити 0 до повної кваліфікації |

Історичний USB inventory від 2026-12-02 не бачив пристрій. Подальша ідентифікація від 2026-12-20 виявила CP2102 на `/dev/cu.usbserial-0001`; актуальний статус наведено у таблиці вище.

## Доповнення 2026-12-04 — Wi-Fi
Користувач надав /v.json з моделлю SmallTV-Ultra та версією Ultra-V9.0.50, що збігаються зі скриншотом Settings. Форма Firmware update доступна. Це ідентифікація заводського ПЗ, не перевірка фізичної Flash, pinout, фактичного OTA slot чи механізму відновлення.

### W5.3 — додатковий факт конфігурації
Loader явно задає `board_build.flash_mode=dout`, основний PlatformIO профіль не задає flash_mode. Фактичні заголовки W5.3 та фізичний режим Flash ще невідомі. `linker_matches_candidate` перевіряє лише 4M1M конфігурацію нашого Loader, а не factory layout.

## W5.4 — кандидатна конфігурація
W5.3 Mac build: заголовки Unified DIO, Loader DOUT, обидва 4 MiB / 40 MHz. W5.4 задає DOUT / 4M1M / 40 MHz у вихідній конфігурації; фактичні нові бінарники ще не отримано. Фізичний режим Flash, JEDEC ID, заводська розмітка, OTA limit, GPIO, незалежне відновлення не підтверджені. Не трактувати відповідність eboot секторів кандидатів як рівність із заводським eboot.

## Доповнення 2026-12-20 — read-only ідентифікація та резервні копії

- Порт `/dev/cu.usbserial-0001` — CP2102 USB-UART. Read-only `esptool flash_id` підтвердив ESP8266EX, кристал 26 MHz, JEDEC manufacturer `0xC4` / device `0x6016`, Flash 4 MiB.
- Зроблено дві незалежні повні read-only копії. `tools/verify_factory_backup.py --expected-size 4194304` підтвердив різні файли однакового розміру й однаковий SHA-256 `798b361b226802c7c9e3389cd78b8e93ad1bc3b46c22aef384c8858520494657`.
- Копії збережено поза source tree у `/Users/kotoleksii/Documents/ChatGPT/GeekDesk-Ultra/Stage8C.12-PRIVATE-HARDWARE-BACKUP/` (каталог 0700, файли 0600). Backup вміст не переглядали. Перевірку відновлення на тестовій платі не виконували.
- Після backup 185 секунд пасивного serial читання не отримали байтів; read-only `chip_id` без reset отримав ROM-відповідь ESP8266. Плата була в bootloader mode, тому активна runtime-прошивка та мережеві сервіси не перевірені.
- Перший після backup 75-секундний capture невідомої прошивки двічі показав `mfln4096=0`; формат логу не збігався зі Stage 8C.12. Після користувацьки дозволеного firmware-only запису Stage 8C.12 serial capture підтвердив Alerts HTTP 200/TLS і прийняття UID 12, а також Open-Meteo MFLN 4096 і прийняття 996-Б chunked forecast. Деталі: `QA-serial-stage8C12-hardware-followup.log`.
- Перша приватна firmware+LittleFS пара з passwordless LocalAdmin і HomeView-подібним logo interstitial записана й верифікована. Wi‑Fi/Alerts сервіси та малий logo mark підтверджені. LocalAdmin не стартує; після відкладеного запуску серійний лог повідомив про недоступний/непридатний cert або key. Приватні PEM-файли офлайн розпакували з LittleFS; OpenSSL підтвердив їх і пару, IP SAN також правильний. Підготовлено diagnostic firmware-only image із safe numeric error code; вона ще не на платі. Поточний LittleFS із Wi‑Fi/Alerts і P‑256 сертифікатом лишається записаним. Browser TLS і settings POST ще не перевірені. Сертифікат самопідписаний.
- TFT controller/геометрія, MOSI/SCLK/DC/RST/CS і backlight polarity не оглянуті фізично; CS залишається конфліктом між GPIO15 source setting і reverse-engineered GND. Дві копії Flash збігаються, але контрольне відновлення не проводилося. Full soak і watchdog залишаються відкритими. Публічний source gate лишається `GD_VERIFIED_HARDWARE=0`.

Докладний журнал: `QA-hardware-id-stage8C12.log`.
