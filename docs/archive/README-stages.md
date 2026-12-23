# GeekDesk Ultra — Stage 8C.37 network runtime candidate

## Stage 8C.37 — запас стека та безпечний журнал аварій

Глибокі шляхи коду використовують менше стека, а дамп після збою більше не друкує вміст пам’яті, лише адреси коду. На платі C37 ще не перевірено. [Звіт C37](../stages/STAGE-8C.37-REPORT.md).

## Stage 8C.36 — коротші мережеві паузи та вимірювання TLS

CPU працює на 160 МГц, невдалий TLS handshake одразу скидає з’єднання, а Alerts.in.ua завжди використовує малий TLS-буфер. Новий журнал показує тривалість DNS/TCP/TLS і стан heap. Мережевий запит лишається синхронним. На платі C36 пауза зменшилася до близько 2 с, але стався один Soft WDT. [Звіт C36](../stages/STAGE-8C.36-REPORT.md).

## Stage 8C.35 — завершення TLS-дедлайну та менший стартовий heap

П’ятихвилинний C34 запуск на платі не пройшов приймання: Alerts запит тривав 10,5 с без тіла, Open-Meteo не пройшов heap preflight, а максимальна пауза відображення сягнула 10,5 с. Soft WDT у цьому вікні не спостерігався. C35 перевіряє два джерела тиску на heap і дедлайни: не розбирає локальний TLS сертифікат/ключ під час звичайного старту, а після спливу абсолютного TLS дедлайну закриває сокет, щоб буферизовані байти не продовжували HTTP читання.

C35 зберігає fail-closed Alerts, перевірки TLS і framing, memory preflight, LittleFS, UID 12 та публічний gate `GD_VERIFIED_HARDWARE=0`. Це source candidate. Production приймання вимагає свіжого запуску на платі з прийнятими Alerts і weather даними, обмеженим draw gap, відсутністю watchdog та перевіреною LocalAdmin поведінкою. [QA](../engineering/QA.md) · [звіт C35](../stages/STAGE-8C.35-REPORT.md) · [звіт C34](../stages/STAGE-8C.34-REPORT.md) · [галерея](../../design/preview.html).

## Stage 8C.33 — HomeView, знак коледжу та Хвилина мовчання

Головна зберігає фірмовий синій `#00235E`; дата вирівняна зі знаком коледжу, підтверджений відбій позначається зеленим, а о 09:00 за Києвом показується тиха повноекранна картка мовчання. Докладні відомості про C33 та подальший запуск плати наведено у [звіті](../stages/STAGE-8C.33-REPORT.md).

**Stage 8C.29 — LocalAdmin request lifecycle.** A pending device-status request is cancelled when its tab is hidden or a newer foreground refresh starts; `/api/status` reports the C29 candidate label. With the user's separate authorization, private C29 gate=1 firmware and LittleFS were installed and verified on the device. See the [report](../stages/STAGE-8C.29-REPORT.md).

## Earlier stages

**Stage 8C.28 — accessible LocalAdmin navigation.** The active settings section now follows the URL on direct entry and browser back/forward navigation, with a semantic `aria-current="location"`. Stage 8C.27 foreground status refresh and Stage 8C.26 request deadlines remain. Native/UBSan and ESP8266 target build results are recorded in the [report](../stages/STAGE-8C.28-REPORT.md). Hardware gate remains 0; no Flash writes or physical acceptance are claimed.

**Stage 8C.27 — live LocalAdmin status.** The device status panel refreshes every 60 seconds while the page is visible, refreshes immediately when the user returns, and pauses requests in a hidden tab. Automatic updates stay quiet for screen readers. Existing 8-second request bounds and manual refresh remain. [Report](../stages/STAGE-8C.27-REPORT.md).

**Stage 8C.26 — bounded LocalAdmin requests.** Browser requests for settings and diagnostics stop after 8 seconds, release loading states, explain the connection timeout and keep the existing retry path available. HTTPS, CSRF, manual diagnostics refresh, upstream TLS deadlines and HomeView cadence are unchanged. [Report](../stages/STAGE-8C.26-REPORT.md).

**Stage 8C.24 — visible college identity and accessible local screens.** The Home signature is 32 px; the native full-screen college render is available as an automatic-saver preview in LocalAdmin. Diagnostics follows system light/dark, larger text, a 44 px touch target, semantic name/value pairs, high contrast and forced colors. [Report](../stages/STAGE-8C.24-REPORT.md).

## Previous stage

**Stage 8C.23 — shared fail-closed HTTP framing policy.** Alerts.in.ua and Open-Meteo now use one pure C++ response policy for status, Content-Length, close-delimited and chunked framing, identity encoding, body limits and Age metadata. The full native and UBSan suites pass (**555 checks each**), including 27 new policy cases. ESP8266 target build: firmware 634 544 Б (`6296f171…`), app slot 630 387/1 044 464 Б, IRAM 28 915/32 768 Б, static DRAM 45 440 Б + 56 Б `.noinit`; LittleFS readback 10/10. Gate=0; no device write. Synchronous `HTTPClient::GET()` remains a separate latency issue. [Report](../stages/STAGE-8C.23-REPORT.md).

**Stage 8C.22 — footer-only repaint.** Зміни свіжості погоди або статусу тривоги перемальовують тільки нижню смугу погодного екрана. Повний native-набір (**528 перевірок**) та ESP8266 target build пройшли; firmware 634 128 Б, gate=0, LittleFS readback 10/10. Кандидат лишається NOT APPROVED для встановлення; фізичний екран не змінювали. [Звіт](../stages/STAGE-8C.22-REPORT.md).

**Stage 8C.21 — виправлення таймера HomeView.** Після втрати свіжості та повторного підтвердження тієї самої тривоги розклад повноекранних карток більше не починає цикл заново. Головна лишається між картками; активна тривога й надалі має малу постійну плашку та періодичні повноекранні картки погоди, знака коледжу й тривоги. Target build PASS, public hardware gate=0; реальна ротація після встановлення ще не підтверджена. [Звіт](../stages/STAGE-8C.21-REPORT.md).

Stage 8C.20 додав read-only сторінку `https://<ip>/diagnostics` у firmware, без оновлення LittleFS. [Звіт](../stages/STAGE-8C.20-REPORT.md).

**Stage 8C.19 — runtime performance diagnostics.** `/api/status` отримав лічильники й фазові таймінги; C20 додає до них вбудовану сторінку. [Звіт](../stages/STAGE-8C.19-REPORT.md).

**Stage 8C.18 — діагностика POST LocalAdmin.** Для `/api/settings` додано безпечний журнал відповіді й закриття. Валідний POST усе ще потребує перевірки на платі. [Звіт](../stages/STAGE-8C.18-REPORT.md).

Stage 8C.17 збільшив знак коледжу на весь екран 240×240 без підпису, зі статусною капсулою під час тривоги. Target build PASS; кадр на TFT і ротація не перевірені. [Звіт](../stages/STAGE-8C.17-REPORT.md).

У Stage 8C.16 додано окремі таймінги `GET`, body, close і total для Alerts.in.ua та Open-Meteo. Це дає змогу локалізувати затримку, але синхронний запит лишається блокуючим. [Звіт](../stages/STAGE-8C.16-REPORT.md).

HomeView залишається основним екраном; повноекранні погодна, коледжна та тривожна картки мають рівні слоти, а нова/змінена підтверджена тривога перериває розклад. У Stage 8C.15 скорочено повторне очікування ACK у LocalAdmin; успішність valid-CSRF POST усе ще потребує перевірки на платі. Усі профілі залишаються апаратно заблокованими (`GD_VERIFIED_HARDWARE=0`).


**Stage 8C.4 — HOST CANDIDATE NOT APPROVED.** Хостовий клієнт використовує існуючу успішну збірку 8C.3, без повторної компіляції та резервування ревізії. `python3 tools/wifi_deployment_client.py rehearse --factory-zip PATH` — локальна HTTP-репетиція; `factory-check` — лише GET діагностика. Фізичний запис/активація заблоковані. Див. [звіт](../stages/STAGE-8C.4-REPORT.md).


**Stage 8C.3 — поточний SOURCE NOT APPROVED (partial).** Блокова сесія інсталяції та повернення до pinned factory image, повторний readback, RTC copy adapter; усі шість маршрутів запису заблоковано незмінним gate=0. Host rehearsal лише офлайн; actual sender/browser installer не завершено. Build-only `python3 tools/build_wifi_only.py --factory-zip PATH`. [Звіт](../stages/STAGE-8C.3-REPORT.md).

**Stage 8C.2 — поточний SOURCE NOT APPROVED (partial).** DIO / 4 MiB / 40 MHz, pinned offline factory ZIP, оцінка переходу 4M3M→4M1M, авторизований read-only post-Loader export кандидатної старої FS. Build-only `python3 tools/build_wireless_deployment.py --factory-zip PATH`. Target BLOCKED_TOOLCHAIN; physical write/activation та network write routes DISABLED. Повна передміграційна копія й незалежне відновлення відсутні. [Звіт](../stages/STAGE-8C.2-REPORT.md).

**Stage 8B.7 — історичний SOURCE NOT APPROVED.** Product Design Review: уточнено ритм Weather, навігацію Faces, незалежне перемальовування модулів, mobile DOM/visual order і доступність довгого preview. Native/UBSan 563/563, Python 49+84, HTTP/DOM 58/58; 35 кадрів незмінні й 11 оновлені. Target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_product_review.py` з наявною Release Authority. [Звіт](../stages/STAGE-8B.7-REPORT.md), [галерея](../../design/preview.html). Фізичне встановлення заблоковано.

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


**Stage 8A.W3.3 — попередній source candidate, NOT APPROVED.** RAM-only image admission; локальний RSA-підпис маніфесту та pin SHA-256, без запису Flash. Main W1 незмінний. 77 нових Native/UBSan checks кожний, 13 нових Python tests. Цільова компіляція W3.3 BLOCKED_TOOLCHAIN; потрібна збірка на Mac через `python3 tools/build_wifi_admission.py`. Див. [звіт](../stages/STAGE-8A.W3.3-REPORT.md). Нижче — історичні записи.


**Stage 8A.W3.2 — історичний source candidate, NOT APPROVED.** Build-only wrapper підготовлено, 12 нових host-тестів пройдено; target build BLOCKED_TOOLCHAIN. Main W1 та Loader W3.1 runtime незмінні. Див. [звіт](../stages/STAGE-8A.W3.2-REPORT.md). Нижче — історичні записи.


**Stage 8A.W3.1: окремий діагностичний ESP8266 Loader у `migration-loader/`, приватний AP і read-only status; запис/OTA не реалізовано. SOURCE NOT APPROVED; main W1 / hardware gate 0. Див. [звіт](../stages/STAGE-8A.W3.1-REPORT.md).**


**Поточний пакет — Stage 8A.W3 Migration Preflight, SOURCE NOT APPROVED (2026-12-04).** Основна прошивка без змін, версія W1. Модель SmallTV-Ultra і версія Ultra-V9.0.50 підтверджені наданою відповіддю /v.json. Offline preflight реалізовано; Python 49/49. Loader, OTA, перенесення LittleFS і відновлення не реалізовані. Див. [STAGE-8A.W3-PREFLIGHT-REPORT.md](../stages/STAGE-8A.W3-PREFLIGHT-REPORT.md).


**Поточний source candidate — Stage 8A.W1 Wi-Fi-first, NOT APPROVED (2026-12-04).** Див. [STAGE-8A.W1-REPORT.md](../stages/STAGE-8A.W1-REPORT.md). Native/UBSan 449 кожний, Python 39; ESP8266 build заблоковано через відсутність PlatformIO. OTA не реалізовано, hardware gate 0. Нижче — історичні записи попередніх етапів.


**Поточний етап — Stage 8A.2 Hardware Discovery, BLOCKED: macOS не бачить USB-пристрій або USB-UART порт. Firmware Stage 8A.1 лишається NOT APPROVED; див. STAGE-8A.2-HARDWARE-DISCOVERY-REPORT.md.**


**Історичний етап — Stage 7C (Reliability & Safety), source candidate, НЕ схвалено для встановлення.** Нативні перевірки пройшли, але цільова компіляція заблокована через відсутність PlatformIO. Попередні показники пам’яті, хеші та звіти Stage 7B нижче є історичними, не результатами Stage 7C. Бінарники Stage 7B навмисно вилучено з нового пакета; вони залишаються в оригінальному архіві. Див. [STAGE-7C-REPORT.md](../stages/STAGE-7C-REPORT.md).

Stage 8A.1 build artifact-и залишаються кандидатами NOT APPROVED. Stage 8A.2 не ідентифікував плату, бо USB не перелічено; backup не створено, hardware gate GD_VERIFIED_HARDWARE=0. Деталі: STAGE-8A.2-HARDWARE-DISCOVERY-REPORT.md.

Описи Stage 1–6 нижче пояснюють контракти ядра й первісний стан окремих модулів. Згадки «ще не реалізовано» в тих розділах стосуються модульного етапу; поточний стан їх інтеграції в ESP8266 описано у FIRMWARE-INTEGRATION.md та Stage 8A.1 звіті. Фізичний пристрій не перевірявся.

## Модуль
`include/geekdesk/AlertState.h` — політика стану тривоги без Arduino, мережі, динамічної пам'яті чи залежностей. `tests/alert_state_test.cpp` — нативні регресійні перевірки. `./run-native-tests.sh` — запуск через C++11 компілятор.

Стан Unknown не означає відбій. При втраті зв'язку або старінні даних останнє підтверджене активне попередження зберігається. Частковий або попередній стан не знімає активне попередження. Зміна території скидає контекст і відкидає попередні відповіді. Після перезапуску відновлена історична тривога не вважається свіжою.

## Контракт інтеграції
- Один послідовний запит за раз, `beginRequest()` повертає ідентифікатор, `accept()` або `fail()` споживають його. Адаптер перевіряє HTTPS/TLS, HTTP-код, повноту відповіді, територію, джерело та доступні часові мітки. Не передавати Clear для порожніх, пошкоджених або неоднозначних даних.
- 64-бітний монотонний годинник від запуску; не передавати сирий 32-бітний millis() чи NTP epoch. У виробничому коді потрібне безперервне розширення millis() з обліком переповнення.
- TTL 60 секунд — початкова політика локальної свіжості отримання, НЕ гарантія актуальності даних провайдера. Відомі помилки з'єднання скидають свіжість негайно. Відсутність часу джерела потрібно позначати окремо.
- Під час активного `warning` Clock/Home лишається основним екраном із постійною компактною карткою; повноекранний Warning має окремий короткий розклад. Unknown + warning зберігає останню відому тривогу й показує очікування оновлення. Partial: часткова тривога, точний стан обраної території потребує уточнення. Preliminary: попередня загроза. Не підміняти ці стани відбоєм.
- Цей незалежний модуль не виконує збереження чи мережеві запити. У прошивці територіальне налаштування, планувальник, час, TLS і Alerts.in.ua інтегровані окремими модулями; двослотове сховище зберігає налаштування та історичну активну тривогу. OTA не реалізовано. Модуль не визначає час початку тривоги.

## Джерела
- https://github.com/GeekMagicClock/smalltv-ultra
- https://github.com/giovi321/smalltv-mod (WTFPL)
- https://github.com/u1pns/smalltv-ultra (MIT)
- https://github.com/iodn/geekmagic-tv-esp8266 (MIT)
- https://github.com/robinlanger/glancebox (MIT)
- https://giovi321.github.io/smalltv-mod/getting-started/hardware/
- https://devices.esphome.io/devices/geekmagic-ultra/
- https://devs.alerts.in.ua/webservice
- https://devs.alerts.in.ua/topics
- https://open-meteo.com/en/docs
- https://arduino-esp8266.readthedocs.io/en/stable/esp8266wifi/bearssl-client-secure-class.html

## Stage 2 — незалежні компоненти ядра
`ClockCore.h`: 64-бітний монотонний час, валідований UTC-якір, робота без мережі до знеструмлення. Межі часу 2020–2099 є перевіркою правдоподібності, не доказом справжності NTP. Stage 7B адаптер використовує `configTime` і правила Europe/Kyiv; NTP не автентифікований криптографічно, а час перевіряється лише на правдоподібність. DST не перевірявся на ESP8266.

`NetworkScheduler.h`: один HTTPS-транспорт, пріоритет тривоги, резерв часу перед наступною перевіркою, backoff і дедлайни 8/10 с. У Stage 7B дедлайн задачі передається до BearSSL і обмежує DNS/TCP/TLS handshake, HTTP заголовки та тіло; адаптер лишається синхронним і може затримати рендер до завершення або тайм-ауту задачі. `finish()` повідомляє завершення запиту, але не є дозволом публікувати дані. До зміни стану перевіряються id, дедлайн, онлайн-стан, територія та валідність відповіді. TLS-перевірка вимагає встановленого часу; `setInsecure()` не використовується. Реальну затримку на ESP8266 ще не виміряно. Деталі тайм-аутів: [FIRMWARE-INTEGRATION.md](../engineering/FIRMWARE-INTEGRATION.md).

`DisplayPolicy.h`: попередження має пріоритет, яскравість не нижче 35% при попередженні, навіть коли вночі встановлено 0. Айдентика коледжу показується статичним екраном у циклі: 8 секунд після 60 секунд роботи, далі раз на 30 хвилин; активне/застаріле попередження повністю блокує цей екран. Малий знак коледжу в alert view не перекриває рівень, дію чи територію. PNG та маска походять з наданого логотипу. Фізично новий рендер ще не перевірено. PWM адаптер цільово скомпільовано, але фактичну підсвітку та GPIO потрібно перевірити на пристрої. `design/preview.html`: браузерний ескіз 240×240, не live firmware UI. `design/DESIGN.md`: специфікація та відомі прогалини.

## Stage 3 — графіка годинника
`DisplayRenderer.h`: рендеринг RGB565 у приймач `Surface`, без повноекранного буфера у прошивці. Фіксовані комірки цифр, оновлення лише змінених символів, дата, компактна температура, прості власні погодні піктограми, стан тривоги, повноекранне попередження, нічний режим, недоступні/застарілі дані. `DisplayData` отримує місцевий час і стан від Runtime; сам рендерер не синхронізує NTP, не застосовує DST та не завантажує API. Погодний екран інтегровано через `WeatherRenderer.h`; тривалість тривоги не показується, бо обране джерело не надає потрібного часу початку. `TftSurface.h` і TFT_eSPI адаптер цільово скомпільовані. GPIO, ST7789, SPI, порядок байтів, обертання, інверсію та PWM ще треба перевірити на фізичному пристрої. У профілі збірки `TFT_CS=15`, але реверс-інжиніринговий опис сумісного SmallTV Ultra вказує на CS, прив’язаний до GND; цей конфлікт лишається відкритим. Частковий рендеринг збережено; об'єкти створюються один раз у `src/main.cpp`.

`DisplayGlyphs.h`: згенеровані 4-бітові маски відкритого Inter, PROGMEM для ESP8266. Генератор: `tools/generate_glyphs.py` (потребує Pillow і локально встановленого Inter). Ліцензія та атрибуція: `licenses/Inter.txt`. Оригінальні файли шрифтів не включено. `design/renders/` — фактичні PNG із нативного RGB565 рендерера з демонстраційними значеннями. `design/preview.html` залишається концептом Stage 2, не джерелом фактичних PNG.

TFT_eSPI API: https://github.com/Bodmer/TFT_eSPI/blob/master/TFT_eSPI.h . Порядок байтів адаптера підлягає перевірці на фізичному дисплеї.

## Stage 4 — погодний модуль та Apple Weather
`WeatherCore.h`: модель поточної погоди й шести майбутніх годин, RAM-кеш, захист від відповіді попереднього населеного пункту, старих і повторних відповідей, TTL 30 хвилин, негайна позначка неактуальності після помилки/відсутності Wi-Fi. Після знеструмлення кеш не відновлюється: погода недоступна до успішного запиту. Не записуємо кожну відповідь у Flash.

`OpenMeteoDecode.h`: спільний строгий декодер схеми Open-Meteo, типів, одиниць, часових міток, масивів та WMO-кодів. `OpenMeteoArduino.h`: адаптер ArduinoJson **6.x**, обмеження тіла й JSON-документа 4096 байтів, без копіювання рядків у документі (mutable input); адаптер входить до успішної цільової компіляції ESP8266. Stage 7B також додає синхронний HTTP/TLS транспорт у `src/main.cpp`; один live Open-Meteo response пройшов host-перевірку спільного декодера, але не ESP8266 TLS. Запит за координатами, рекомендована частота 15 хвилин, 7 погодинних записів з поточною годиною, 6 майбутніх у кеші, 1 доба; `timezone=auto`, `timeformat=unixtime`, Celsius. П'ять комірок видно одночасно на LCD; шоста з'являється при закінченні попередньої години. Ймовірність опадів стосується попередньої години до мітки прогнозу; null не замінюється нулем.

Stage 7B транспорт використовує `weatherUrl()` для координат із налаштувань, перевірений BearSSL CertStore, HTTP 200, повноту й розмір тіла до 4096 Б, і відхиляє відповідь після скасування запиту. TLS з'єднання закривається перед декодуванням JSON для зниження пікового heap. Геокодування та UI вибору міста ще не реалізовані; координати вводяться вручну. Підписи годинного прогнозу для будь-яких координат рахуються за `utc_offset_seconds` із відповіді. Провайдер фіксує цей зсув на всю відповідь, тому DST-перехід усередині шестигодинного вікна може зсунути мітки. Один live-запит успішно декодовано; DST-перехід, межі доби та форма відповіді біля опівночі потребують окремої перевірки.

`WeatherRenderer.h`: погодний екран RGB565, вертикальні градієнти з 2×2 dithering, власні векторні символи, тонкі цифри Inter Display Light, нічний режим і окремі повідомлення freshness. При активній тривозі Runtime повертає Clock/Home, крім рівного 10-секундного слота погоди, де залишається компактний фактичний статус тривоги; прямий погодний renderer за замовчуванням зберігає захист і не ховає тривогу. Не використовує повноекранний framebuffer на пристрої. `design/weather-gallery.png` — фактичні нативні рендери 240×240 з синтетичними даними.

Дані: Open-Meteo (CC BY 4.0; https://open-meteo.com/en/license). Безкоштовний API для некомерційного використання, без гарантій доступності: https://open-meteo.com/en/terms . Документація: https://open-meteo.com/en/docs . Атрибуція має також бути в майбутньому вебінтерфейсі. Локальні тести: потрібні C++11, pkg-config, libjson-c-dev; `./run-native-tests.sh`. Рендери: `mkdir -p /tmp/gd-renders && ./run-native-tests.sh /tmp/gd-renders`.

## Alerts.in.ua — поточний єдиний провайдер
`include/geekdesk/AlertsInUa.h` декодує офіційну v2 IoT-карту `https://api.alerts.in.ua/v2/iot/active_air_raid_alerts.json`. Документація підтверджує UID 12 для Запорізької області. `N` означає відбій, `R` — активну червону тривогу, `Y` — жовту попередню загрозу, `P` — часткову тривогу, пробіл — непризначений UID. Декодер приймає задокументовану карту без лапок або простий JSON-рядок, не обрізає початкові пробіли, а невідомі символи, помилки, надмірний розмір і відсутній UID дають Unknown. Транспорт вимагає перевірений TLS, HTTP 200, повне тіло до 4096 Б і відсутній або нульовий `Age`; авторизація йде в `Authorization: Bearer …`.

Поточне налаштування — область UID 12. Місто Запоріжжя має окремий UID 564, але UI не пропонує його й не підміняє область автоматично. Відсутність `Age` або `Age: 0` не доводить свіжість джерела; карта не має часової мітки.

У Stage 7B провайдер тимчасово змінювався на UkraineAlarm. Stage 8C.12 повертає Alerts.in.ua як єдине джерело за поточним рішенням користувача. Транспорт синхронний, а затримка та watchdog ще не виміряні на ESP8266. Поточна специфікація — у [FIRMWARE-INTEGRATION.md](../engineering/FIRMWARE-INTEGRATION.md).

`AlertState.h` зберігає попередження також після прострочення часткової тривоги або попередньої загрози; червоний стан після R знімається лише валідним N. `DisplayRenderer.h` використовує червоний для R, жовтий для Y, нейтральний для P і явне повідомлення про неактуальність. LittleFS зберігає історичну активну тривогу лише для точної території; після перезапуску вона залишається застарілою до нової перевіреної відповіді. Часткові та попередні стани самі по собі не зберігаються між перезапусками. Не зберігати токен у діагностиці. Пристрій — лише додаткове джерело, не замінює офіційні сповіщення.

Час початку та тривалість не показуємо: IoT-карта не містить `started_at`. Детальний `/v1/alerts/active.json` має `started_at`, але завантаження всіх загроз потребує окремої оцінки RAM, точного зіставлення UID, рівня, часу та узгодження з IoT-станом. Не підміняти час оголошення часом локального отримання. У Stage 8C.12 плата отримала live Alerts.in.ua відповідь і прийняла UID 12 як Active/Red (`QA-serial-stage8C12-hardware-followup.log`). Токен не зберігається в source candidate.

Джерела: [Alerts.in.ua API](https://devs.alerts.in.ua/topics) та [офіційний список UID](https://devs.alerts.in.ua/ingres). Код сторонніх клієнтів не переносився. `design/alert-gallery.png` — фактичний RGB565-рендер, демонстраційні дані.

## Stage 6 — Control Center
`web/index.html` — українська адаптивна сторінка в стилі Apple Settings, автономні CSS/JS без CDN, світла/темна тема. `web/demo.py` залишається окремим локальним **host-only** HTTP-симулятором на 127.0.0.1. Сторінка прошивки працює через HTTPS/TLS 1.2 без пароля; сервер приймає з’єднання лише з підмережі пристрою, обмежує Host поточною IPv4 адресою, а POST-зміни перевіряє через точний Origin і CSRF. Це дозволяє кожному пристрою у тій самій підмережі змінювати налаштування. Для запуску демо на Mac/PC з Python 3 та C++11 компілятором:

```sh
python3 web/demo.py
```

Відкрити адресу й ввести випадковий пароль, показані в локальній консолі (типово http://127.0.0.1:8765). Не використовуйте справжні паролі чи токени в демо. Конфігурація у RAM, зберігається між запитами, скидається після завершення процесу. Зразки дисплея — наявні PNG фактичного RGB565-рендерера Stage 3–5, не live-кадри. Браузер змінює яскравість зразка; не генерує нові пікселі для міста/часу. Екран тривоги в попередньому перегляді використовує денну яскравість з мінімумом 35%. У прошивці DisplayPolicy враховує також нічну яскравість.

`SettingsCore.h` — типізовані налаштування, перевірка UTF-8/меж, нічний інтервал через північ, оптимістична ревізія, відмова при помилці persistence, пропуск незмінних записів, ChangeSet для інвалідації кешів. `web/demo.py` має окреме тимчасове RAM-сховище та не тестує LittleFS. Прошивка перевіряє JSON і `Settings`, записує версіонований формат з CRC у два чергові LittleFS слоти, повторно читає новий запис перед прийняттям і відновлюється з іншого валідного слота; host fake filesystem не доводить power-loss поведінку справжньої LittleFS. При зміні координат/назви очищається кеш погоди; при зміні території попередній стан не переноситься. Ключ 12 — UID Запорізької області в Alerts.in.ua. Місто Запоріжжя та інші території залишаються заблокованими. Геокодування не реалізовано, координати вводяться вручну. Europe/Kyiv використовується для годинника; прогнозні локальні підписи використовують зсув із відповіді Open-Meteo для введених координат, з DST-обмеженням, описаним вище.

Host demo API перевіряє власні GET /api/settings, POST /api/login, /api/settings і /api/logout; цей симулятор і далі має пароль та окремий API. Прошивковий `LocalAdmin.h` надає лише перегляд статусу та зміну дисплейних налаштувань (JSON до 1024 Б). `/api/settings` видає випадковий CSRF-маркер, а POST вимагає той самий HTTPS Origin, JSON і маркер. Парольна авторизація, Wi‑Fi/token API та OTA відсутні. Серверу потрібні приватні `/admin.crt.pem` і `/admin.key.pem`; приватний LittleFS також містить `/local.json`. Ці файли лишаються поза репозиторієм і публічним образом. LittleFS ESP8266 не шифрується. Сертифікат самопідписаний, тому браузер покаже попередження довіри; користувач має звірити його відбиток із локально збереженим значенням. Не відкривати інтерфейс в інтернет. Named-curve пара записана у приватний LittleFS і readback-перевірена; LocalAdmin homepage та read-only `/api/settings` відповіли HTTP 200. Пости без/з хибним CSRF повертають 403; valid-CSRF POST зависає без HTTP-відповіді. Після no-op GET підтвердив незмінні settings/revision. Source optimization зібрана, але не встановлена; browser rendering/trust теж не перевірені.

`python3 web/test_demo.py` — у повторному прогоні 15 локальних HTTP-перевірок і 7 офлайн DOM-перевірок через Playwright 1.56.0/Chromium. Прямий перехід браузера на localhost заблоковано політикою тестового середовища; HTTP-перевірки працюють через loopback-сервер, а DOM-тест завантажує той самий HTML зі статичними зображеннями inline та передає дані з перевіреного HTTP-запиту в UI. Це не end-to-end браузерний тест API. `design/control-*.png` — скриншоти Chromium з офлайн DOM. Safari/WebKit і Chrome на реальному пристрої не перевірено.

## Stage 7A — історичний статус
Stage 8C.12 пройшов цільову компіляцію; public build і LittleFS readback зафіксовані у `QA-target-stage8C12.log`. На платі підтверджено Alerts.in.ua, погоду та LocalAdmin GET endpoints. Valid-CSRF POST завис без HTTP-відповіді; no-op залишив settings/revision незмінними. Source optimization зібрана, але на платі не встановлена. Кандидат залишається непідтвердженим для повного release: POST/save, browser trust/render, TFT CS, soak і recovery ще відкриті. `FIRMWARE-INTEGRATION.md` — актуальна специфікація; старі Stage 7A записи нижче — історія.

## Stage 7B — історичний стан кандидата (2026-11-29)

На той час за попереднім рішенням користувача Alerts.in.ua замінили на UkraineAlarm API v3. Live `GET /api/v3/regions` повернув HTTP 403, тож відповідність регіону не підтвердили, запит статусу не викликали. Цей етап історичний; актуальним провайдером є Alerts.in.ua, описаний у Stage 8C.12.

Актуальний кандидат: 566 448 Б, SHA-256 `c028cdef42caf88779f8342b58bfd6e329cff4305014660f585c42dbda15646b`. Витрати слота застосунку — 562 303/1 044 464 Б, IRAM — 28 915/32 768 Б, статична RAM — 43 236 Б плюс 56 Б `.noinit`; LittleFS — 1 024 000 Б. Повний LittleFS образ не байт-відтворюваний через часову мітку кореневого каталогу, а його payload пройшла readback для шести файлів. Це метрики профілю `esp12e`/`4m1m`, не перевірка фізичної плати чи runtime heap.

Повторний прогін: 358/358 нативних, 358/358 UBSan, 28/28 Python і 22/22 HTTP/офлайн DOM перевірки; live Open-Meteo відповідь пройшла host-декодер. `GD_VERIFIED_HARDWARE=0`; GPIO та TFT CS, Flash ID/розмітка, заводська резервна копія, апаратні TLS, watchdog і recovery не підтверджені. Артефакти — кандидати, **не схвалені для встановлення**. Фізичний пристрій не читали й не записували.
