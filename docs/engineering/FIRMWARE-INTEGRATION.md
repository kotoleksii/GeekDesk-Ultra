# Інтеграція прошивки — Stage 8C.12 (історичні Stage 7B–8A)

**Stage 8C.12 — target services, alert-corner logo, and LocalAdmin GET endpoints confirmed.** Alerts.in.ua accepted UID 12 as active/red; Open‑Meteo MFLN 4096 and chunked forecast passed on-device. BearSSL rejected the original certificate because it encoded explicit EC parameters; the P‑256 named-curve cert/key pair passes the matching framework’s parsers and retains IP SAN 192.168.0.122. The private LittleFS image was written only at `0x300000`, and esptool readback verification passed. After normal reset the server announced its HTTPS URL; `GET /` and `GET /api/settings` both returned HTTP 200, and the served cert fingerprint matched the prepared file. POSTs without/with wrong CSRF return 403; valid-CSRF POST times out without an HTTP response. A follow-up GET after no-op confirmed unchanged settings and revision. Source optimization and a new public build pass are recorded, but the candidate was not installed and does not establish a POST fix. Browser rendering/trust remain open. Public gate remains 0. See [STAGE-8C.12-REPORT.md](../stages/STAGE-8C.12-REPORT.md), install QA (локальний файл, не публікується), LocalAdmin QA (локальний файл, не публікується), and logo QA (локальний файл, не публікується).

**Stage 8C.3 — поточний SOURCE NOT APPROVED (partial).** Блокова сесія інсталяції та повернення до pinned factory image, повторний readback, RTC copy adapter; усі шість маршрутів запису заблоковано незмінним gate=0. Host rehearsal лише офлайн; actual sender/browser installer не завершено. Build-only `python3 tools/build_wifi_only.py --factory-zip PATH`. [Звіт](../stages/STAGE-8C.3-REPORT.md).

**Stage 8C.2 — поточний SOURCE NOT APPROVED (partial).** DIO / 4 MiB / 40 MHz, pinned offline factory ZIP, оцінка переходу 4M3M→4M1M, авторизований read-only post-Loader export кандидатної старої FS. Build-only `python3 tools/build_wireless_deployment.py --factory-zip PATH`. Target BLOCKED_TOOLCHAIN; physical write/activation та network write routes DISABLED. Повна передміграційна копія й незалежне відновлення відсутні. [Звіт](../stages/STAGE-8C.2-REPORT.md).

**Stage 8B.7 — історичний SOURCE NOT APPROVED.** Product Design Review: аудит усіх Faces, попереджень і вебпанелі; уточнена композиція прогнозу, незалежне перемальовування трьох модулів, mobile DOM/visual order, доступність довгого preview. Native/UBSan 563/563, Python 49+84, HTTP/DOM 58/58, 35 незмінних і 11 оновлених нативних кадрів. Target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_product_review.py` з наявною Release Authority. [Звіт](../stages/STAGE-8B.7-REPORT.md), [галерея](../../design/preview.html). Фізичне встановлення заблоковано.

**Stage 8B.7 — історичний SOURCE NOT APPROVED.** Product Design Review: уточнено ритм Weather, незалежне перемальовування модулів, навігацію Faces та доступність прев’ю на коротких екранах. Native/UBSan 563 у кожному, Python 49+84, HTTP/DOM 58/58; 35/46 кадрів незмінні. Target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_product_review.py`. [Звіт](../stages/STAGE-8B.7-REPORT.md), [галерея](../../design/preview.html). Фізичне встановлення заблоковано.

**Stage 8B.6 — історичний SOURCE NOT APPROVED.** Personalization: чотири Faces, основний та нічний вибір, ротація 2/4, GDS7/v2 із читанням v1, спільний Web Control Center. Native/UBSan 543, Python 49+84, HTTP/DOM 54/54, 36 незмінних + 10 нових кадрів. Target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_personalization.py`. [Звіт](../stages/STAGE-8B.6-REPORT.md), [галерея](../../design/preview.html). Фізичне встановлення заблоковано.


**Stage 8B.5 — історичний SOURCE NOT APPROVED.** Web Control Center: адаптивна macOS-inspired навігація, каталог прев’ю Digital/Weather, ніч/тривоги, незалежний знімок стану, контроль незбережених змін, збереження чернетки при конфлікті. Native/UBSan PASS, Python 49+84, HTTP/DOM 44/44. Target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_control_center.py` із наявною Release Authority. [Звіт](../stages/STAGE-8B.5-REPORT.md), [галерея](../../design/preview.html). 8B.6 — Personalization (Analog/Modular і реальний вибір Face). Фізичний запис заблоковано.

**Stage 8B.4.1 — історичний SOURCE NOT APPROVED.** HomeView-inspired GeekDesk Faces: Digital/Weather, спільний renderer 10 погодних символів, температура Light 70 px, оригінальне поле атмосфери 3 721 Б і композиція прогнозу зі змішаним фоном. Native/UBSan PASS (43 display, 59 weather), Python 49+84, Web 30/30; 36 нативних PNG, 11 попереджувальних кадрів + weather-alert незмінні. Target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_homeview_design.py` із наявною Release Authority. [Галерея](../../design/preview.html), [звіт](../stages/STAGE-8B.4.1-REPORT.md). Analog/Modular — наступні, не реалізовані. Фізичний запис заблоковано.

**Stage 8B.4 — історичний SOURCE NOT APPROVED.** Weather Experience: атмосферні RGB565 градієнти, 10 оригінальних згладжених символів, спільні токени, незалежний нижній блок статусів. Native/UBSan PASS (43 display, 54 weather), Python 49+84, Web 30/30. Target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_weather_experience.py` з наявною Release Authority. [Галерея](../../design/preview.html), [звіт](../stages/STAGE-8B.4-REPORT.md).

**Stage 8B.3 — історичний SOURCE NOT APPROVED.** Clock Experience: Inter Display SemiBold 78 px, центровані стабільні комірки, Inter Medium 26 px, окремі зони статусів, частковий рендеринг. Native/UBSan PASS (43 display, 49 weather), Python 49+84, Web 30/30. Target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_clock_experience.py` з наявною Release Authority. [Галерея](../../design/preview.html), [звіт](../stages/STAGE-8B.3-REPORT.md).

**Stage 8B.2 — історичний SOURCE NOT APPROVED.** Окремий `ThreatLevel`, незалежний від scope; реальний UkraineAlarm v3 contract рівнів не підтверджено, runtime класифікація заблокована. Жовтий/червоний/невідомий — окремі нативні кадри, власні згладжені символи, системна iOS/macOS ієрархія, час у footer, дія в пріоритеті. Host Native/UBSan PASS, Python 49+84, Web 30/30; target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_alert_design.py` з наявною Release Authority; без Flash write/OTA. [Галерея](../../design/preview.html), [звіт](../stages/STAGE-8B.2-REPORT.md).

**Stage 8B.1 — історичний SOURCE NOT APPROVED.** Автономний аудит дисплея: спільні RGB565 токени, компонування температури за метриками, центрований короткий прогноз, контраст статусу й тривоги, 23 нативні кадри та узгоджене вебпрев’ю. Native/UBSan PASS (31 display, 49 weather у кожному); Python 49+84, Web 22/22. Target BLOCKED_TOOLCHAIN. `python3 tools/build_display_audit.py` — build-only, наявна Release Authority, очікуваний `QUALIFICATION_BUILD_PASS`. [Галерея](../../design/preview.html), [звіт](../stages/STAGE-8B.1-REPORT.md). Stage 8B дозволено лише offline; фізичний запис і апаратний запуск залишаються заблокованими.

**Stage 8A.W5.4 — історичний SOURCE NOT APPROVED (Mac build QUALIFICATION_BUILD_PASS, rev 4).** Уніфіковано кандидатні режими DOUT / 4 MiB / 40 MHz; додано строгий offline parser двох E9-образів Arduino Core 3.1.2, CRC, XOR, padding, меж сегментів та порівняння eboot секторів усіх трьох бінарників. `python3 tools/build_wifi_qualification.py` — build-only із наявною Release Authority. `QUALIFICATION_BUILD_PASS` означає лише валідність кандидатних файлів. Host 8 нових Python тестів, tools 84/84, main 49/49, Native/UBSan main, Loader і Recovery PASS; target BLOCKED_TOOLCHAIN. W5.3 Mac build PASS із header mismatch — історичний. Фізичний запис, HTTP writer та eboot activation заблоковано. Див. [звіт W5.4](../stages/STAGE-8A.W5.4-REPORT.md).

**Stage 8A.W5.3 — історичний SOURCE NOT APPROVED (Mac build PASS; header mismatch).** Installer Core: секторний staging обох pin-образів, readback SHA-256, FF-padding, копіювання LittleFS та підготовка лише пропозиції commit. ESP8266 SDK adapter compile-only, write gate 0, HTTP write routes/RTC activation відсутні. Build-only `python3 tools/build_wifi_installation.py` використовує наявну Release Authority, додає `wireless_installer` з порівнянням заголовків та кандидатною розміткою. Host 170/170 Native і UBSan, Python tools 76/76, main 49/49; target BLOCKED_TOOLCHAIN. W5.2 Mac build PASS — історичний. Див. [звіт W5.3](../stages/STAGE-8A.W5.3-REPORT.md).

**Stage 8A.W5.2 — історичний SOURCE NOT APPROVED (Mac build PASS).** Постійна локальна RSA-2048 release authority, явна одноразова ініціалізація, стабільний публічний ключ, ексклюзивне блокування збірки та монотонне резервування ревізій до компіляції. Підпис GDO1 role 2 і paired manifest одним ключем; firmware вбудовує власну ревізію як мінімум, рівні й старі образи відхиляються. OTA залишається dry-run, hardware gate 0. Target BLOCKED_TOOLCHAIN; W5.1 Mac build PASS — історичний. Перша збірка `python3 tools/build_wifi_release.py --init-authority`, наступні без прапорця. Див. [звіт W5.2](../stages/STAGE-8A.W5.2-REPORT.md). Нижче історичні записи.


**Stage 8A.W5.1 — історичний SOURCE NOT APPROVED (Mac build PASS).** Приватний Unified-профіль поєднує штатний код та Recovery. Спільний RTC Boot Health; вибір режиму до GPIO; за дозволеної апаратури — preflight конфігурації та 20 с на STA/IP, fallback до Recovery до запуску дисплея та HTTPS. Hardware gate 0, поточний Unified-кандидат може лише Recovery (за сумісного Flash); OTA GDO1 role 2 — dry-run. Loader pin-ить Unified, а public normal build лишається контрольним. Host QA: Unified 84/84, Recovery/Boot Health 221/221, OTA 972/972 для кожної ролі (всі у Native й UBSan); Python 49+54. Target BLOCKED_TOOLCHAIN. W4.4 Mac build PASS — історичний. Команда `python3 tools/build_wifi_unified.py`, очікуваний `UNIFIED_BUILD_PASS`. Див. [звіт W5.1](../stages/STAGE-8A.W5.1-REPORT.md). Нижче історичні записи.


**Stage 8A.W4.4 — історичний SOURCE NOT APPROVED (Mac build PASS).** GDO1: RSA-2048/SHA-256 перевірка підписаного маніфесту та потокове приймання Recovery-образу через приватний AP, без запису. Тестова authority генерується локально; фіксований floor ревізії не є durable anti-rollback. Host Native/UBSan 969/969 кожен; target BLOCKED_TOOLCHAIN, Core patch BLOCKED. W4.3 Mac build PASS за звітом користувача, історичний. Команда `python3 tools/build_wifi_ota.py`, очікуваний `OTA_VERIFY_BUILD_PASS`. Див. [звіт W4.4](../stages/STAGE-8A.W4.4-REPORT.md). Нижче історичні записи.

**Stage 8A.W4.3 — поточний SOURCE NOT APPROVED.** Двослотовий журнал Wi-Fi GDW1, CRC-32, ревізія/CAS, перевірка readback, одноразова пропозиція після STA trial (60 с для підтвердження); запис перевірено тільки з mock backend. Target LittleFS adapter read-only, штатний профіль читає журнал після hardware gate, legacy `/local.json` для Wi-Fi лише за порожнього журналу. Recovery залишається RAM-only. Два окремі target build profiles: `normal_application` (public hardware-gated) та `application` (recovery-only, саме його pin-ить Loader). W4.2 Mac build PASS — історичний (Recovery 370256 Б, Loader 282928 Б); W4.3 target BLOCKED_TOOLCHAIN. `python3 tools/build_wifi_recovery.py`, очікуваний `PROVISIONING_BUILD_PASS`. Flash write/OTA/installation BLOCKED. Див. [звіт W4.3](../stages/STAGE-8A.W4.3-REPORT.md). Нижче — історичні записи.

**Stage 8A.W4.2 — історичний SOURCE NOT APPROVED (Mac build PASS за наступним звітом користувача).** Приватний Recovery Boot Health з RTC RAM, 30 с спостереження AP, 3 непідтверджені завантаження → Safe Mode (лише status). Нормальний профіль hardware-gated. W4.1 Mac build PASS (application 573664 Б, Loader 282928 Б) — історичні дані; W4.2 target BLOCKED_TOOLCHAIN. Компіляція: `python3 tools/build_wifi_recovery.py`, очікуваний `BOOT_HEALTH_BUILD_PASS`. Запис Flash/OTA заблоковано. Див. [звіт W4.2](../stages/STAGE-8A.W4.2-REPORT.md). Нижче — історичні записи.

**Stage 8A.W4.1 — історичний SOURCE NOT APPROVED.** Приватний Recovery Core до GPIO/LittleFS, AP та авторизований RAM-only Wi-Fi trial; нормальний профіль hardware-gated. W3.4 Mac build PASS (Loader 282928 Б). W4.1 target BLOCKED_TOOLCHAIN; запис Flash/OTA не реалізовано. Команда: `python3 tools/build_wifi_recovery.py`. Див. [звіт W4.1](../stages/STAGE-8A.W4.1-REPORT.md). Нижче історичні записи.


**Stage 8A.W3.4 — історичний SOURCE NOT APPROVED.** Парний manifest v2, LittleFS dry-run admission, candidate staging layout, host-only sector-copy simulation. W3.3 Mac build PASS (282448 Б Loader); W3.4 target BLOCKED_TOOLCHAIN. Flash write, activation та реальне wireless deployment заблоковані. Main W1 незмінний, hardware gate 0. Див. [звіт W3.4](../stages/STAGE-8A.W3.4-REPORT.md). Нижче історичні записи.


**Stage 8A.W3.3 — актуальний source candidate, NOT APPROVED.** RAM-only image admission; локальний RSA-підпис маніфесту та pin SHA-256, без запису Flash. Main W1 незмінний. 77 нових Native/UBSan checks кожний, 13 нових Python tests. Цільова компіляція W3.3 BLOCKED_TOOLCHAIN; потрібна збірка на Mac через `python3 tools/build_wifi_admission.py`. Див. [звіт](../stages/STAGE-8A.W3.3-REPORT.md). Нижче — історичні записи.


**Stage 8A.W3.2 — історичний source candidate, NOT APPROVED.** Build-only wrapper підготовлено, 12 нових host-тестів пройдено; target build BLOCKED_TOOLCHAIN. Main W1 та Loader W3.1 runtime незмінні. Див. [звіт](../stages/STAGE-8A.W3.2-REPORT.md). Нижче — історичні записи.


**Stage 8A.W3.1: окремий діагностичний ESP8266 Loader у `migration-loader/`, приватний AP і read-only status; запис/OTA не реалізовано. SOURCE NOT APPROVED; main W1 / hardware gate 0. Див. [звіт](../stages/STAGE-8A.W3.1-REPORT.md).**


**Поточний пакет — Stage 8A.W3 Migration Preflight, SOURCE NOT APPROVED (2026-12-04).** Основна прошивка без змін, версія W1. Модель SmallTV-Ultra і версія Ultra-V9.0.50 підтверджені наданою відповіддю /v.json. Offline preflight реалізовано; Python 49/49. Loader, OTA, перенесення LittleFS і відновлення не реалізовані. Див. [STAGE-8A.W3-PREFLIGHT-REPORT.md](../stages/STAGE-8A.W3-PREFLIGHT-REPORT.md).


**Поточний source candidate — Stage 8A.W1 Wi-Fi-first, NOT APPROVED (2026-12-04).** Див. [STAGE-8A.W1-REPORT.md](../stages/STAGE-8A.W1-REPORT.md). Native/UBSan 449 кожний, Python 39; ESP8266 build заблоковано через відсутність PlatformIO. OTA не реалізовано, hardware gate 0. Нижче — історичні записи попередніх етапів.


**Поточний контроль — Stage 8A.2 Hardware Discovery, BLOCKED: USB пристрій не перелічений macOS. Firmware Stage 8A.1 лишається NOT APPROVED; GD_VERIFIED_HARDWARE=0.


**Історичний етап — Stage 7C (Reliability & Safety), source candidate, НЕ схвалено для встановлення.** Нативні перевірки пройшли, але цільова компіляція заблокована через відсутність PlatformIO. Попередні показники пам’яті, хеші та звіти Stage 7B нижче є історичними, не результатами Stage 7C. Бінарники Stage 7B навмисно вилучено з нового пакета; вони залишаються в оригінальному архіві. Див. [STAGE-7C-REPORT.md](../stages/STAGE-7C-REPORT.md).

## Статус

Stage 8A.2 USB inventory не виявив USB device/serial port; chip/Flash ID та backup не отримані. Жодного serial port не відкривали. Документи: STAGE-8A.2-HARDWARE-DISCOVERY-REPORT.md, HARDWARE-FACTS.md, FACTORY-BACKUP-MANIFEST.md і FACTORY-RECOVERY-PLAN.md.

Stage 8A.1 firmware і LittleFS успішно зібрані двічі build-only, включно з повтором після локального clean; firmware SHA-256 відтворився. Кандидат NOT APPROVED. Пристрій не читали й не змінювали; модель, заводську версію, Flash ID, розмітку та recovery не підтверджено. GD_VERIFIED_HARDWARE=0 залишено навмисно. Поточні числа й SHA-256 наведені нижче; деталі в STAGE-8A.1-REPORT.md.

Історична перевірка Stage 7B джерела тривог: GET /api/v3/regions завершився HTTP 403; тіло не передавалося декодеру, точний ID Запорізької області не отримано, а endpoint стану регіону не викликався. Причина 403 невідома. Поточний аудит не повторював зовнішні запити. Виробниче зіставлення лишається порожнім, опитування вимкнене, стан — Unknown. Деталі: QA-live-ukrainealarm-stage7B-2026-11-29.log.

Під час аудиту виявлено невирішену розбіжність CS дисплея: `platformio.ini` задає `TFT_CS=15`, але [відкритий реверс-інжиніринговий опис SmallTV Ultra](https://github.com/Times-Z/GeekMagic-Open-Firmware/blob/develop/readme.md#pin-wiring) вказує, що CS постійно під’єднаний до GND. Це не підтверджено на конкретному Ultra‑V9.0.50. Поточне значення є лише припущенням збірки; перед апаратним запуском потрібно перевірити плату. Апаратний gate залишається `GD_VERIFIED_HARDWARE=0`.

Історичний артефакт Stage 7B: `firmware.bin` (лише в початковому ZIP). Контрольна сума й повний звіт: `BUILD-MANIFEST.md` (локальний файл, не публікується), `SHA256SUMS.txt` (локальний файл, не публікується).

## Поточна цільова збірка та пам’ять — Stage 8A.1

| Вимір | Результат кандидата |
| --- | ---: |
| Профіль PlatformIO | ESP-12E, 80 MHz, 4 MB, 4M1M (не вимір фізичного пристрою) |
| Firmware .bin | 568,240 Б |
| Firmware SHA-256 | ec7c2d947fd475e5a6d373d2605129e34d524e4f48fbbbf1d7cdf21509037f95 |
| Секції Flash у app slot | 564,091 / 1,044,464 Б; запас 480,373 Б |
| IRAM | 28,915 / 32,768 Б; запас 3,853 Б |
| Статична DRAM; .noinit окремо | 43,384 Б; 56 Б |
| LittleFS | 1,024,000 / 1,024,000 Б; фінальний образ SHA-256 895713b6990143a4e3ebf4ff7460aefa286d4eaaf7e2f2451d14ec2a00af684b |
| Readback | 6 із 6 allowlist-файлів, байтова відповідність |

Firmware SHA збігся в двох повних компіляціях. Повний LittleFS SHA змінився через root-volume timestamp; staged payload у двох збірках збігся byte-for-byte. Heap, найбільший блок і пікове TLS-споживання не вимірювалися. Див. артефакти Stage 8A.1 у artifacts/Stage-8A.1-TARGET-VERIFICATION-CANDIDATE-NOT-APPROVED/.

## Історична ціль збірки та пам’ять — Stage 7B

| Вимір | Результат кандидата |
| --- | ---: |
| Профіль PlatformIO | `esp12e`, 80 MHz, 4 MB (профіль збірки, не вимір фізичного пристрою) |
| Формат Flash | `eagle.flash.4m1m.ld`: 1,044,464 Б для застосунку та 1,024,000 Б для LittleFS |
| `firmware.bin` | 566,448 Б |
| SHA-256 | `c028cdef42caf88779f8342b58bfd6e329cff4305014660f585c42dbda15646b` |
| Flash-секції лінкера | 562,303 / 1,044,464 Б; у слоті лишається 482,161 Б |
| IRAM (`.text` + `.text1`) | 28,915 / 32,768 Б; лишається 3,853 Б |
| Сума секцій (`.data` + `.rodata` + `.bss`) | 43,236 / 81,920 Б; `.noinit` ще 56 Б |
| Образ LittleFS | 1,024,000 Б, розмір розділу; публічна сторінка, чотири PNG та 167 відкритих CA-коренів |

Це фактичні розміри ELF для зафіксованого профілю збірки. Вони не підтверджують реальний розмір Flash конкретного екземпляра. IRAM має лише 3,853 Б запасу; кожна нова бібліотека потребує повторної перевірки. На цій платі serial виміряв heap/maxBlock 24,928/24,400 Б під час Alerts HTTPS, 16,000/15,552 Б під час погодного TLS handshake та 26,064/24,400 Б у пізнішому idle heartbeat. LocalAdmin homepage та settings GET пройшли; ці вимірювання не є повним soak або найгіршим можливим memory profile.

Provisioning журналює лише причини раннього виходу або недоступності CertStore/локального HTTPS-сервера; значення credentials і токенів не журналюються. Тимчасові C-буфери SSID і пароля Wi-Fi очищаються після використання або відхилення конфігурації; тіло запиту, CSRF-буфер і локальний JSON-документ LocalAdmin очищаються на всіх шляхах виходу. Токен Alerts.in.ua залишається лише в RAM, поки його потребує мережевий адаптер. Прошивковий LocalAdmin працює без пароля, але обмежений Host, адресою підмережі, HTTPS Origin і CSRF для змін.

ESP8266 Arduino Core повідомляє попередження TFT_eSPI про невизначений `TOUCH_CS`; цей ST7789-кандидат не використовує сенсорні функції. Цільова компіляція завершилась успішно без помилок.

## Склад інтеграції

- `Runtime` координує час, один активний мережевий запит, кеш погоди, стан тривоги, розклад екранів та компактне/періодичне alert presentation.
- Під час попередження Головна лишається основним екраном і показує постійну HomeView-style картку. `WarningScreenSchedule` одразу показує full-screen alert при новому попередженні або підтвердженій зміні, потім на 10 секунд раз на 10 хвилин. Alert polling і fail-closed clear semantics не змінюються; відбій приймається лише за свіжим `N`. Під час активного попередження повноекранний логотип коледжу пропускається.
- Під час попередження Головна лишається основним екраном і показує постійну HomeView-style картку. `WarningScreenSchedule` одразу показує full-screen alert при новому попередженні або підтвердженій зміні, потім на 10 секунд раз на 10 хвилин. Alert polling і fail-closed clear semantics не змінюються; відбій приймається лише за свіжим `N`. Під час активного попередження повноекранний логотип коледжу пропускається.
- Вихідна погода й Alerts.in.ua використовують BearSSL із `CertStore`, перевірку TLS та повноти HTTP-відповіді. Для тривог виконується лише `GET /v2/iot/active_air_raid_alerts.json` з `Authorization: Bearer …`; відповідь є картою, де позиція символа дорівнює UID. UID 12 офіційно відповідає Запорізькій області. Декодер приймає тільки `N`, `R`, `Y`, `P` та пробіл; `N` підтверджує відбій, `R` — червону тривогу, `Y` — жовту попередню загрозу, `P` — часткову тривогу, пробіл — непризначений UID і Unknown. Початкові пробіли не обрізаються. Неповна, невідома чи неоднозначна відповідь не підтверджує відбій; ненульовий `Age`, відсутні/невалідні CA-корені, індекс, NTP-час, токен або Wi-Fi не можуть перетворити Unknown на Clear. Відсутність `Age` чи локальний TTL 60 с не доводять свіжість upstream-даних: карта не містить timestamp. Публічний Mozilla CA archive `/certs.ar` входить до LittleFS; `initCertStore()` створює локальний індекс `/certs.idx` під час ініціалізації. Контракт і UID звірені з [офіційною документацією Alerts.in.ua](https://devs.alerts.in.ua/topics) та [каталогом UID](https://devs.alerts.in.ua/ingres).
- `LittleFsStateStore` записує версіоновані налаштування та маркер історичної активної тривоги у два чергові файли `/gd-state-a.bin` і `/gd-state-b.bin`. CRC32 охоплює заголовок і дані. Перед прийняттям змін перевіряється повторне читання запису; після пошкодження одного слота вибирається інший валідний. Якщо обидва непридатні — використовуються безпечні типові налаштування, а `storageRecovered` сигналізує про відновлення. Автоформатування вимкнене.
- Flash пишеться лише після зміни налаштувань або переходу активної тривоги/підтвердженого відбою; кожне опитування не створює запис. Після перезапуску відновлена тривога залишається історичною та застарілою до нової перевіреної відповіді. Часткові й попередні стани самі по собі не стають збереженою активною тривогою.
- `LocalAdmin` обслуговує HTTPS на порту 443, TLS 1.2, локальну сторінку налаштувань і попередні перегляди. BearSSL має одне місце в RAM для повторної TLS-сесії браузера. Немає HTTP fallback, OTA, файло-завантаження, cookie/session, login або password routes. `Host` має збігатися з поточною IPv4 адресою пристрою (з необов’язковим `:443`), `remoteIP` мусить бути з тієї самої підмережі, а кожен POST — мати точний HTTPS `Origin`, JSON і CSRF. Усі пристрої у підмережі можуть змінювати дисплейні налаштування. HTTP parser обмежує заголовки 1,536 Б і тіло 1,024 Б. Загальний `maximumTransactionMs` 5 с охоплює TLS handshake, читання запиту, відповідь і закриття; `main` пропускає локальний обробник, якщо готове опитування тривоги настане не пізніше ніж за 5 с. Це обмеження коду ще не вимірювалося на платі. Зміни проходять ту саму валідацію та двослотове сховище.
- Рендерери Stage 3–5 і часткове оновлення збережені. Стан панелі тривог явно показує підтверджений відбій, активну, часткову чи попередню загрозу, застаріле попередження або невідомий стан.

### Локальні файли конфігурації

Пристрій читає `/local.json` із полями `ssid`, `password`, `alertsInUaToken` і внутрішнім ключем `territory: 12` (Запорізька область). Для сумісності зі старим provisioning `ukraineAlarmToken` приймається, якщо нового `alertsInUaToken` немає; будь-яке з цих значень надсилається лише Alerts.in.ua в Bearer-заголовку. Без токена опитування вимкнене, стан Unknown, але Wi‑Fi та погода працюють. UID 564 міста Запоріжжя не використовується, і автоматичного fallback із міста на область немає. LocalAdmin працює без пароля, але потребує приватних `/admin.crt.pem` і `/admin.key.pem`; доступ обмежений пристроями тієї самої підмережі. Старий сертифікат із explicit EC parameters відхилявся BearSSL; named-curve P‑256 пару записано до приватного LittleFS і перевірено readback, після RESET HTTPS GET `/` та `/api/settings` повернули HTTP 200. POST без/з хибним CSRF повертає 403, valid-CSRF POST зависає без відповіді; GET після no-op підтвердив незмінні settings/revision. Нова оптимізація no-op source зібрана, але не встановлена.

Вхідний TLS-сервер очікує окремі `/admin.crt.pem` і `/admin.key.pem` із сумісною парою RSA або EC. Публічний `/certs.ar` для перевірки зовнішніх API входить до кандидатного LittleFS образу; BearSSL створює `/certs.idx` на самому пристрої. `/local.json`, сертифікат і приватний ключ до публічного кандидата не входять. Для цієї плати причиною BearSSL `reason=4` виявились explicit EC parameters у старому сертифікаті; нова named-curve P‑256 пара пройшла BearSSL і OpenSSL parsing та match checks. Приватний LittleFS із новою парою записано за `0x300000` і перевірено readback; після звичайного RESET read-only GET `/` та `/api/settings` пройшли HTTP 200. LittleFS на ESP8266 не шифрується; `/local.json` зберігає мережевий пароль і API-токен у відкритому вигляді. Не додавати ці файли до репозиторію, збіркових логів або загального артефакту.

Сертифікат локального сервера має бути унікальним для пристрою. Браузер попереджатиме про самопідписаний сертифікат, доки користувач вручну не перевірить його відбиток і не довірить сертифікат. Поточний кандидат не показує відбиток у вебпанелі; автентичність потрібно перевірити поза пристроєм під час майбутнього контрольованого provisioning.

## Час, мережа та watchdog

- У `fetch()` використано синхронний `HTTPClient::GET`; лише одна операція виконується одночасно, мережевий планувальник віддає пріоритет тривозі, а пізня відповідь не публікується.
- Коли Alerts.in.ua transport налаштований і його запит настане протягом 5 с, `main` пропускає синхронний локальний HTTPS обробник. Це кодове обмеження для пріоритету тривоги, не виміряний результат апаратного watchdog або затримки.
- BearSSL 3.1.2 не має публічного setter абсолютного дедлайну secure handshake. `tools/patch_esp8266_core.py` додає `setSecureTimeout()`: один спільний бюджет 4 с на вихідні DNS + TCP + TLS handshake або 5 с на вхідний HTTPS TLS handshake. Під час TLS handshake кожен блокувальний socket-виклик обмежується мінімумом stream timeout і залишку активних дедлайнів. Доданий `setTimeout()` forwarding передає stream timeout у TLS context і TCP socket; після handshake кожна блокувальна операція читання/запису обмежена 1 с або меншим залишком дедлайну. Вихідний `setRequestTimeout()` переносить дедлайн задачі планувальника до BearSSL до виклику `HTTPClient::GET`; він охоплює DNS, TCP, TLS handshake, HTTP заголовки й читання тіла (8 с для тривоги, 10 с для погоди). Пізня або неповна відповідь не публікується. Статичний MFLN probe не змінюється. Транспорт лишається синхронним: основний цикл не малює кадри до завершення/тайм-ауту запиту. Реальна верхня затримка, точність дедлайну та watchdog-поведінка на ESP8266 не виміряні.
- Host-side OpenSSL 3.5 TLS 1.2 handshake з `api.open-meteo.com` отримав MFLN ServerHello extension id 1/value `0x04` (4096) і валідний сертифікат. Наступний приватний firmware-only target run підтвердив BearSSL MFLN 4096 на ESP8266 і прийняв live Open-Meteo chunked response: `complete=1`, `bytes=996`, `decoded=1`, cache `accepted=1` (`QA-serial-stage8C12-hardware-followup.log`).
- TLS цикл Core викликає `optimistic_yield()`, а читання тіла та HTTP parser віддають керування між байтами. Це знижує ризик watchdog reset, але не гарантує прийнятної затримки кадру під час повільної мережі. Живі мережеві тайм-аути, heap, найбільший блок і watchdog/72-годинний soak не перевірялися.
- Для Alerts.in.ua та Open-Meteo зберігаються окремі BearSSL TLS-сесії лише в RAM; їхній абсолютний строк — до 10 хвилин від першого успішного TLS-з’єднання, без ковзного продовження. Після перезапуску або завершення строку потрібен повний TLS handshake з CertStore. Дозволене сервером відновлення сесії успадковує попередню автентифікацію та не виконує повторну перевірку ланцюжка сертифікатів; це прискорює повторні запити, але не усуває блокування першого handshake і не робить транспорт асинхронним.
- Погодинні мітки прогнозу використовують `utc_offset_seconds` з відповіді Open-Meteo, тому рахуються для заданих координат, а не лише Запоріжжя. Провайдер фіксує цей зсув на всю відповідь і ігнорує DST-переходи всередині прогнозного вікна; біля такого переходу локальна година може бути зсунутою. Поведінку описано в [документації Open-Meteo](https://open-meteo.com/en/docs); один live response для координат за замовчуванням успішно пройшов host-декодер (`QA-live-openmeteo.log`). Перевірка BearSSL/ArduinoJson на ESP8266, DST-переходу й добової межі лишається відкритою. NTP не автентифікований криптографічно. До перевіреного часу TLS до зовнішніх сервісів не запускається. POSIX-перехід DST для годинника Києва перевірено на хості, не на ESP8266.

## Відтворювана збірка

Потрібні Python 3.9+, PlatformIO Core 6.1.18, macOS-компілятор `c++`, `pkgconf` і `json-c` для нативних тестів. PlatformIO зафіксує `espressif8266@4.2.1`, Arduino Core 3.1.2, Xtensa GCC 10.3.0, TFT_eSPI 2.5.43 та ArduinoJson 6.21.5. `build-candidate.sh` копіює Core platform/packages у `.pio/platformio-core`, встановлює `PLATFORMIO_CORE_DIR` до цієї теки й накладає BearSSL timeout shim лише на копію проєкту. Якщо API Core змінився, preflight зупиняє збірку замість тихої зміни патча. Вихідний кеш читається з `PLATFORMIO_SOURCE_CORE_DIR` або `~/.platformio`.

Після `pio run -t clean` виконано повну цільову збірку й наступний повторний build. Обидва прогони дали firmware SHA-256 `c028cdef42caf88779f8342b58bfd6e329cff4305014660f585c42dbda15646b` (566,448 Б). Логи: `QA-target-stage7B-clean-ukrainealarm-2026-11-29.log` та `QA-target-stage7B-repeat-ukrainealarm-2026-11-29.log`. LittleFS payload має нормалізовані часові мітки й пройшла readback-порівняння шести файлів; повний образ змінює SHA-256 через часову мітку кореня, яку `mklittlefs` бере з годинника хоста. Відтворюваність підтверджена для firmware-бінарника в цьому середовищі, але не для повного LittleFS образу. Ідемпотентність BearSSL shim перевірена у `QA-core-timeout-shim.log`; версії зафіксовані у `QA-toolchain-stage7B.log`.

```sh
python3 -m venv .venv-platformio
.venv-platformio/bin/python -m pip install platformio==6.1.18
PATH="$PWD/.venv-platformio/bin:$PATH" ./build-candidate.sh
./run-native-tests.sh
./run-ubsan-tests.sh
```

`build-candidate.sh` готує відкриті UI-файли та перевірений архів публічних CA-коренів у `.pio/fs-data`, задає всім файлам сталий час payload, встановлює зафіксовані залежності, застосовує timeout shim, виконує `pio run`, `pio run -t size` та `pio run -t buildfs`, перевіряє ELF-секції й заголовок firmware, розпаковує LittleFS image відповідною геометрією та побайтово звіряє всі allowlist файли. Скрипт створює окремі кандидати firmware і LittleFS із SHA-256; він не містить `upload`, `uploadfs`, `erase_flash` чи `write_flash`. LittleFS image не є provisioning образом: він містить лише статичний сайт, чотири попередні перегляди та публічний CA archive, без `/local.json`, API-токена чи приватного ключа.

Для нативних тестів на macOS встановити `pkgconf` і `json-c` (наприклад, `brew install pkgconf json-c`). Для відтворення host HTTP/Chromium набору окремо встановити зафіксований Playwright і Chromium:

```sh
python3 -m venv .venv-webtest
.venv-webtest/bin/python -m pip install playwright==1.56.0
.venv-webtest/bin/python -m playwright install chromium
.venv-webtest/bin/python web/test_demo.py
python3 tests/test_live_ukrainealarm.py
PYTHONPATH=. python3 tests/test_verify_factory_backup.py
./tools/test-live-openmeteo.sh
```

Host набір тестує демосервер і офлайн DOM; він не симулює BearSSL сервер чи браузерну сесію на ESP8266. `python3 tests/test_live_ukrainealarm.py` моделює відповіді без мережі. Для live-перевірки використовується `python3 tools/test_live_ukrainealarm.py`: прихований prompt, TLS-перевірка системним сховищем, заборона redirect, raw `Authorization` header, спершу `/api/v3/regions`, потім — лише після точного зіставлення регіону — scoped alerts endpoint. У QA 2026-11-29 перший GET повернув HTTP 403; тіло не декодовано, другий endpoint не викликався, причина відмови невідома. Лог не містить ключа чи відповіді. Live Open-Meteo перевірка зафіксована в `QA-live-openmeteo-stage7B-2026-11-29.log`; мережеві перевірки не входять до build gate.

## Безпечне встановлення та відновлення

Процедуру запису зараз не можна безпечно виконати: немає фізичного пристрою для підтвердження ESP/Flash ID, GPIO, способу підключення, розмітки Flash та ревізії дисплея. Окремо лишається невирішений конфлікт CS: GPIO15 у профілі збірки проти GND у згаданому reverse-engineering. `GD_VERIFIED_HARDWARE=0` залишає периферійні вузли вимкненими. Кандидат не готовий до встановлення, а вбудований OTA та оновлення LittleFS через вебпанель відсутні. Точні offset-и, порт і команда прошивання навмисно не вказані до звірки плати.

Підготовчий порядок до будь-якого майбутнього встановлення:

1. На конкретному пристрої провести лише read-only ідентифікацію MCU, Flash ID/обсягу, USB-UART або іншого сервісного інтерфейсу, boot strap GPIO та ST7789 з’єднання. Звірити їх із профілем PlatformIO і схемою розділів.
2. Після звірки команди з версією інструмента та [офіційною документацією Espressif для ESP8266](https://docs.espressif.com/projects/esptool/en/latest/esp8266/esptool/basic-commands.html) виконати лише `flash_id` і `read_flash`. Для esptool 3.x синтаксис повного читання такий: `python <esptool.py> --chip esp8266 --port <ПІДТВЕРДЖЕНИЙ_ПОРТ> read_flash 0x0 <ПІДТВЕРДЖЕНИЙ_РОЗМІР_БАЙТІВ> <ЗОВНІШНІЙ_ШЛЯХ>/factory-a.bin`; окремою командою зчитати другий файл. Розмір `0x400000` застосовувати лише після підтвердження 4 MiB за Flash ID. `read_flash` читає Flash пристрою та записує файл на комп’ютері, а не в пристрій. Знайдений esptool 3.0 успішно запускається з ізольованого Python PlatformIO (`version` і `read_flash --help`); системний Python 3.13 не має `pyserial`. Пакети не встановлювали. Фізичний `flash_id` або `read_flash` ще не запускався.
3. Зберегти дві незалежні копії поза репозиторієм і перевірити точний розмір та SHA-256: `python3 tools/verify_factory_backup.py --expected-size <ПІДТВЕРДЖЕНИЙ_РОЗМІР_БАЙТІВ> <factory-a.bin> <factory-b.bin>`. Перевірка працює офлайн, відхиляє однаковий inode, неправильний розмір і файл, що змінився під час читання. Синтетичні тести: `python3 -m unittest discover -s tests -p 'test_verify_factory_backup.py'`. Однакові хеші підтверджують побайтову рівність файлів, але не доводять незалежність захоплення чи можливість відновлення. Не продовжувати, якщо копії різняться або читання неповне.
4. На окремій сумісній тестовій платі перевірити відновлення однієї копії заводського Flash, контроль цілісності після запису та штатне завантаження. Документувати обладнання, адреси й інструменти з фактичних результатів.
5. Окремо підготувати provisioning `/local.json`, індивідуальний серверний ключ/сертифікат і довірений CertStore у закритому сховищі; звірити, що секрети не потрапили до репозиторію, збіркового логу чи публічного LittleFS образу. Перевірити формат firmware та файлової системи на тестовому пристрої.
6. Тільки після проходження попередніх пунктів, завершення тестів запуску/відновлення та окремого погодження користувача визначити точні параметри встановлення для перевіреного екземпляра. Зберегти журнал версій і хешів. У разі помилки відновлювати тільки перевірену заводську копію за протестованою процедурою.

Ці пункти описують потрібні контрольні ворота, а не дозвіл на запис. До їх проходження не задавати `GD_VERIFIED_HARDWARE=1` і не застосовувати жодну команду фізичного запису.

## Відкриті блокери перед першим встановленням та 1.0.0

1. Фізично звірити ESP8266/ESP-12F, Flash ID та обсяг, GPIO/boot strap, ST7789 SPI mode, RGB/BGR, інверсію, поворот і підсвічування. Поточний `esp12e` pin map є кандидатом; TFT CS GPIO15 проти GND лишається нерозв’язаним.
2. Після фізичної ідентифікації створити дві незалежні резервні копії заводської Ultra‑V9.0.50 прошивки, звірити їх офлайн і реально перевірити відновлення на сумісній тестовій платі.
3. Після окремого дозволу виконати апаратні перевірки LittleFS, локального HTTPS/TLS і авторизації, heap, мережевих дедлайнів, watchdog, дисплея, пріоритету тривоги та поведінки після втрати зв’язку.
4. Виконати read-only live-запит Alerts.in.ua з токеном через прихований prompt; перевірити Bearer-заголовок, HTTP 200, повноту, відсутність кешованої відповіді та фактичне декодування UID 12. До цього конкретний live-стан не підтверджений, хоча API-контракт і UID задокументовані.
5. Перевірити provisioning локальних секретів і унікального серверного сертифіката в контрольованому середовищі; підтвердити повний образ і процедуру відновлення на правильній тестовій платі. Окреме погодження користувача потрібне перед будь-яким записом.

Не використовувати цей дисплей як єдине джерело сповіщень про повітряну тривогу.
