Warning: truncated output (original token count: 12465)
Total output lines: 183

# GeekDesk Ultra — Stage 8C.24 HomeView and accessible diagnostics

**Stage 8C.24 — visible college identity and accessible local screens.** The Home signature is 32 px (up from 22 px); the native full-screen college render is available as an automatic-saver preview in LocalAdmin. Diagnostics follows system light/dark, larger text, a 44 px touch target, semantic name/value pairs, high contrast and forced colors. Native/UBSan: 557/557; gallery and LittleFS staging tests: 3/3 each; build-tool isolation tests: 2/2; both page scripts pass Node syntax checks. ESP8266 target build PASS: firmware 635,360 B, app slot 631,211/1,044,464 B, IRAM 28,915/32,768 B, static DRAM 45,456/81,920 B; LittleFS readback 11/11. Hardware gate remains 0; C24 was not installed and `HTTPClient::GET()` remains synchronous. [Report](STAGE-8C.24-REPORT.md).

## Previous stage

**Stage 8C.23 — shared fail-closed HTTP framing policy.** Alerts.in.ua and Open-Meteo now use one pure C++ response policy for status, Content-Length, close-delimited and chunked framing, identity encoding, body limits and Age metadata. The full native and UBSan suites pass (**555 checks each**), including 27 new policy cases. ESP8266 target build: firmware 634 544 Б (`6296f171…`), app slot 630 387/1 044 464 Б, IRAM 28 915/32 768 Б, static DRAM 45 440 Б + 56 Б `.noinit`; LittleFS readback 10/10. Gate=0; no device write. Synchronous `HTTPClient::GET()` remains a separate latency issue. [Report](STAGE-8C.23-REPORT.md).

**Stage 8C.22 — footer-only repaint.** Зміни свіжості погоди або статусу тривоги перемальовують тільки нижню смугу погодного екрана. Повний native-набір (**528 перевірок**) та ESP8266 target build пройшли; firmware 634 128 Б, gate=0, LittleFS readback 10/10. Кандидат лишається NOT APPROVED для встановлення; фізичний екран не змінювали. [Звіт](STAGE-8C.22-REPORT.md).

**Stage 8C.21 — виправлення таймера HomeView.** Після втрати свіжості та повторного підтвердження тієї самої тривоги розклад повноекранних карток більше не починає цикл заново. Головна лишається між картками; активна тривога й надалі має малу постійну плашку та періодичні повноекранні картки погоди, знака коледжу й тривоги. Target build PASS, public hardware gate=0; реальна ротація після встановлення ще не підтверджена. [Звіт](STAGE-8C.21-REPORT.md).

Stage 8C.20 додав read-only сторінку `https://<ip>/diagnostics` у firmware, без оновлення LittleFS. [Звіт](STAGE-8C.20-REPORT.md).

**Stage 8C.19 — runtime performance diagnostics.** `/api/status` отримав лічильники й фазові таймінги; C20 додає до них вбудовану сторінку. [Звіт](STAGE-8C.19-REPORT.md).

**Stage 8C.18 — діагностика POST LocalAdmin.** Для `/api/settings` додано безпечний журнал відповіді й закриття. Валідний POST усе ще потребує перевірки на платі. [Звіт](STAGE-8C.18-REPORT.md).

Stage 8C.17 збільшив знак коледжу на весь екран 240×240 без підпису, зі статусною капсулою під час тривоги. Target build PASS; кадр на TFT і ротація не перевірені. [Звіт](STAGE-8C.17-REPORT.md).

У Stage 8C.16 додано окремі таймінги `GET`, body, close і total для Alerts.in.ua та Open-Meteo. Це дає змогу локалізувати затримку, але синхронний запит лишається блокуючим. [Звіт](STAGE-8C.16-REPORT.md).

HomeView залишається основним екраном; повноекранні погодна, коледжна та тривожна картки мають рівні слоти, а нова/змінена підтверджена тривога перериває розклад. У Stage 8C.15 скорочено повторне очікування ACK у LocalAdmin; успішність valid-CSRF POST усе ще потребує перевірки на платі. Усі профілі залишаються апаратно заблокованими (`GD_VERIFIED_HARDWARE=0`).


**Stage 8C.4 — HOST CANDIDATE NOT APPROVED.** Хостовий клієнт використовує існуючу успішну збірку 8C.3, без повторної компіляції та резервування ревізії. `python3 tools/wifi_deployment_client.py rehearse --factory-zip PATH` — локальна HTTP-репетиція; `factory-check` — лише GET діагностика. Фізичний запис/активація заблоковані. Див. [звіт](STAGE-8C.4-REPORT.md).


**Stage 8C.3 — поточний SOURCE NOT APPROVED (partial).** Блокова сесія інсталяції та повернення до pinned factory image, повторний readback, RTC copy adapter; усі шість маршрутів запису заблоковано незмінним gate=0. Host rehearsal лише офлайн; actual sender/browser installer не завершено. Build-only `python3 tools/build_wifi_only.py --factory-zip PATH`. [Звіт](STAGE-8C.3-REPORT.md).

**Stage 8C.2 — поточний SOURCE NOT APPROVED (partial).** DIO / 4 MiB / 40 MHz, pinned offline factory ZIP, оцінка переходу 4M3M→4M1M, авторизований read-only post-Loader export кандидатної старої FS. Build-only `python3 tools/build_wireless_deployment.py --factory-zip PATH`. Target BLOCKED_TOOLCHAIN; physical write/activation та network write routes DISABLED. Повна передміграційна копія й незалежне відновлення відсутні. [Звіт](STAGE-8C.2-REPORT.md).

**Stage 8B.7 — історичний SOURCE NOT APPROVED.** Product Design Review: уточнено ритм Weather, навігацію Faces, незалежне перемальовування модулів, mobile DOM/visual order і доступність довгого preview. Native/UBSan 563/563, Python 49+84, HTTP/DOM 58/58; 35 кадрів незмінні й 11 оновлені. Target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_product_review.py` з наявною Release Authority. [Звіт](STAGE-8B.7-REPORT.md), [галерея](design/preview.html). Фізичне встановлення заблоковано.

**Stage 8B.6 — історичний SOURCE NOT APPROVED.** Personalization: чотири Faces, основний та нічний вибір, ротація 2/4, GDS7/v2 із читанням v1, спільний Web Control Center. Native/UBSan 543, Python 49+84, HTTP/DOM 54/54, 36 незмінних + 10 нових кадрів. Target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_personalization.py`. [Звіт](STAGE-8B.6-REPORT.md), [галерея](design/preview.html). Фізичне встановлення заблоковано.


**Stage 8B.5 — історичний SOURCE NOT APPROVED.** Web Control Center: адаптивна macOS-inspired навігація, каталог прев’ю Digital/Weather, ніч/тривоги, незалежний знімок стану, контроль незбережених змін, збереження чернетки при конфлікті. Native/UBSan PASS, Python 49+84, HTTP/DOM 44/44. Target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_control_center.py` із наявною Release Authority. [Звіт](STAGE-8B.5-REPORT.md), [галерея](design/preview.html). 8B.6 — Personalization (Analog/Modular і реальний вибір Face). Фізичний запис заблоковано.

**Stage 8B.4.1 — історичний SOURCE NOT APPROVED.** HomeView-inspired GeekDesk Faces: Digital/Weather, спільний renderer 10 погодних символів, температура Light 70 px, оригінальне поле атмосфери 3 721 Б і композиція прогнозу зі змішаним фоном. Native/UBSan PASS (43 display, 59 weather), Python 49+84, Web 30/30; 36 нативних PNG, 11 попереджувальних кадрів + weather-alert незмінні. Target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_homeview_design.py` із наявною Release Authority. [Галерея](design/preview.html), [звіт](STAGE-8B.4.1-REPORT.md). Analog/Modular — наступні, не реалізовані. Фізичний запис заблоковано.

**Stage 8B.4 — історичний SOURCE NOT APPROVED.** Weather Experience: атмосферні RGB565 градієнти, 10 оригінальних згладжених символів, спільні токени, незалежний нижній блок статусів. Native/UBSan PASS (43 display, 54 weather), Python 49+84, Web 30/30. Target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_weather_experience.py` з наявною Release Authority. [Галерея](design/preview.html), [звіт](STAGE-8B.4-REPORT.md).

**Stage 8B.3 — історичний SOURCE NOT APPROVED.** Clock Experience: Inter Display SemiBold 78 px, центровані стабільні комірки, Inter Medium 26 px, окремі зони статусів, частковий рендеринг. Native/UBSan PASS (43 display, 49 weather), Python 49+84, Web 30/30. Target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_clock_experience.py` з наявною Release Authority. [Галерея](design/preview.html), [звіт](STAGE-8B.3-REPORT.md).

**Stage 8B.2 — історичний SOURCE NOT APPROVED.** Окремий `ThreatLevel`, незалежний від scope; реальний UkraineAlarm v3 contract рівнів не підтверджено, runtime класифікація заблокована. Жовтий/червоний/невідомий — окремі нативні кадри, власні згладжені символи, системна iOS/macOS ієрархія, час у footer, дія в пріоритеті. Host Native/UBSan PASS, Python 49+84, Web 30/30; target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_alert_design.py` з наявною Release Authority; без Flash write/OTA. [Галерея](design/preview.html), [звіт](STAGE-8B.2-REPORT.md).

**Stage 8B.1 — історичний SOURCE NOT APPROVED.** Автономний аудит дисплея: спільні RGB565 токени, компонування температури за метриками, центрований короткий прогноз, контраст статусу й тривоги, 23 нативні кадри та узгоджене вебпрев’ю. Native/UBSan PASS (31 display, 49 weather у кожному); Python 49+84, Web 22/22. Target BLOCKED_TOOLCHAIN. `python3 tools/build_display_audit.py` — build-only, наявна Release Authority, очікуваний `QUALIFICATION_BUILD_PASS`. [Галерея](design/preview.html), [звіт](STAGE-8B.1-REPORT.md). Stage 8B дозволено лише offline; фізичний запис і апаратний запуск залишаються заблокованими.

**Stage 8A.W5.4 — історичний SOURCE NOT APPROVED (Mac build QUALIFICATION_BUILD_PASS, rev 4).** Уніфіковано кандидатні режими DOUT / 4 MiB / 40 MHz; додано строгий offline parser двох E9-образів Arduino Core 3.1.2, CRC, XOR, padding, меж сегментів та порівняння eboot секторів усіх трьох бінарників. `python3 tools/build_wifi_qualification.py` — build-only із наявною Release Authority. `QUALIFICATION_BUILD_PASS` означає лише валідність кандидатних файлів. Host 8 нових Python тестів, tools 84/84, main 49/49, Native/UBSan main, Loader і Recovery PASS; target BLOCKED_TOOLCHAIN. W5.3 Mac build PASS із header mismatch — історичний. Фізичний запис, HTTP writer та eboot activation заблоковано. Див. [звіт W5.4](STAGE-8A.W5.4-REPORT.md).

**Stage 8A.W5.3 — історичний SOURCE NOT APPROVED (Mac build PASS; header mismatch).** Installer Core: секторний staging обох pin-образів, readback SHA-256, FF-padding, копіювання LittleFS та підготовка лише пропозиції commit. ESP8266 SDK adapter compile-only, write gate 0, HTTP write routes/RTC activation відсутні. Build-only `python3 tools/build_wifi_installation.py` використовує наявну Release Authority, додає `wireless_installer` з порівнянням заголовків та кандидатною розміткою. Host 170/170 Native і UBSan, Python tools 76/76, main 49/49; target BLOCKED_TOOLCHAIN. W5.2 Mac build PASS — історичний. Див. [звіт W5.3](STAGE-8A.W5.3-REPORT.md).

**Stage 8A.W5.2 — історичний SOURCE NOT APPROVED (Mac build PASS).** Постійна локальна RSA-2048 release authority, явна одноразова ініціалізація, стабільний публічний ключ, ексклюзивне блокування збірки та монотонне резервування ревізій до компіляції. …5465 tokens truncated…ss. При активній тривозі Runtime повертає Clock/Home, крім рівного 10-секундного слота погоди, де залишається компактний фактичний статус тривоги; прямий погодний renderer за замовчуванням зберігає захист і не ховає тривогу. Не використовує повноекранний framebuffer на пристрої. `design/weather-gallery.png` — фактичні нативні рендери 240×240 з синтетичними даними.

Дані: Open-Meteo (CC BY 4.0; https://open-meteo.com/en/license). Безкоштовний API для некомерційного використання, без гарантій доступності: https://open-meteo.com/en/terms . Документація: https://open-meteo.com/en/docs . Атрибуція має також бути в майбутньому вебінтерфейсі. Локальні тести: потрібні C++11, pkg-config, libjson-c-dev; `./run-native-tests.sh`. Рендери: `mkdir -p /tmp/gd-renders && ./run-native-tests.sh /tmp/gd-renders`.

## Alerts.in.ua — поточний єдиний провайдер
`include/geekdesk/AlertsInUa.h` декодує офіційну v2 IoT-карту `https://api.alerts.in.ua/v2/iot/active_air_raid_alerts.json`. Документація підтверджує UID 12 для Запорізької області. `N` означає відбій, `R` — активну червону тривогу, `Y` — жовту попередню загрозу, `P` — часткову тривогу, пробіл — непризначений UID. Декодер приймає задокументовану карту без лапок або простий JSON-рядок, не обрізає початкові пробіли, а невідомі символи, помилки, надмірний розмір і відсутній UID дають Unknown. Транспорт вимагає перевірений TLS, HTTP 200, повне тіло до 4096 Б і відсутній або нульовий `Age`; авторизація йде в `Authorization: Bearer …`.

Поточне налаштування — область UID 12. Місто Запоріжжя має окремий UID 564, але UI не пропонує його й не підміняє область автоматично. Відсутність `Age` або `Age: 0` не доводить свіжість джерела; карта не має часової мітки.

У Stage 7B провайдер тимчасово змінювався на UkraineAlarm. Stage 8C.12 повертає Alerts.in.ua як єдине джерело за поточним рішенням користувача. Транспорт синхронний, а затримка та watchdog ще не виміряні на ESP8266. Поточна специфікація — у [FIRMWARE-INTEGRATION.md](FIRMWARE-INTEGRATION.md).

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
