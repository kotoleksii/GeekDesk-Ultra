# QA та приймання

**Stage 8C.53 — HOST PASS / PUBLIC TARGET BUILD PASS / BOARD NOT ACCEPTED.** Native та UBSan пройшли з json-c й ArduinoJson. Обидва давні падіння перевірено на чистому main, виправлено застарілі перевірки порядку запуску та повторно пройдено 5/5 і 8/8. Статичний розрахунок шляху збереження — 1 552 Б із лімітом 3 496 Б після резерву. Публічна збірка gate=0, LittleFS readback 11/11. Вимірювання на платі, приватний LittleFS і добовий запуск відкриті. [Звіт](../stages/STAGE-8C.53-REPORT.md) і [план перевірки](BOARD-ACCEPTANCE-8C.53.md).

**Stage 8C.37 — HOST PASS / TARGET BUILD PASS / НЕ ВСТАНОВЛЕНО.** Native **594 PASS**, UBSan PASS, LocalAdmin/host runner **13/13**. Firmware gate=0 **642 176 Б**, IRAM **28 903/32 768 Б**, static DRAM **53 432 Б**. Runtime не перевірено. [Звіт](../stages/STAGE-8C.37-REPORT.md).

**Stage 8C.36 — HOST PASS / TARGET BUILD PASS / DEVICE: ОДИН SOFT WDT.** Native **594 PASS**, UBSan PASS, LocalAdmin/host runner **13/13**, BearSSL patch ідемпотентний. Firmware gate=0 **642 352 Б**, IRAM **28 903/32 768 Б**, static DRAM **53 448 Б**. На платі 11,5 хв: Alerts 42/42, погода 2/2, `drawGapMaxMs` 1961 мс, `stackFreeMin` 48 Б. [Звіт](../stages/STAGE-8C.36-REPORT.md).

**Stage 8C.35 — HOST PASS / TARGET BUILD PASS / DEVICE ACCEPTANCE BLOCKED.** Native та UBSan: **594 перевірки PASS** кожен; окремі LocalAdmin lifecycle перевірки: **9/9 PASS**; host runner: **3/3 PASS**; BearSSL patch повторно застосовується байт-ідентично. ESP8266 Core 3.1.2 / PlatformIO 4.2.1 build: **637 456 Б**, SHA-256 `6664fe0ea8cac27f2b1c73db0c03e096b4013b57f3b0af50e3ed61b794c5911c`; app slot **633 307/1 044 464 Б**, IRAM **28 915/32 768 Б**, static DRAM **45 536 Б** + `.noinit` **56 Б**; LittleFS readback **11/11**. Приватний gate=1 firmware: **637 456 Б**, SHA-256 `3160a77381250bbea9fc8d9c6715925915024fbd8709791b13403945c4030a64`; він не входить до GitHub або публічного пакета. На цьому Mac не виявлено target USB-UART port, тож C35 не встановлювався і runtime ще не перевірено. Публічний gate=0. [Звіт](../stages/STAGE-8C.35-REPORT.md) · [C34 runtime evidence](../stages/STAGE-8C.34-REPORT.md).

**Stage 8C.34 — цільовий build PASS; апаратний прийом відкритий.** `./run-native-tests.sh`: **594 перевірки PASS**; `./run-ubsan-tests.sh`: **594 PASS**; LocalAdmin lifecycle: **8/8 PASS** у кожному наборі; `test_host_runner_headers.py`: **3/3 PASS**; `test_patch_esp8266_core.py`: PASS і повторне застосування байт-у-байт. ESP8266 Core 3.1.2 / PlatformIO 4.2.1 / ESP-12E target build: **PASS**, firmware **637 344 Б**, SHA-256 `1c382be01fafb37e3527497076d8854705b22d79f1b5d38170e472d7ec9e6451`; app slot **633 195/1 044 464 Б**, IRAM **28 915/32 768 Б**, static DRAM **45 536 Б** + `.noinit` **56 Б**. LittleFS build/readback **11/11**, **1 024 000 Б**; public `GD_VERIFIED_HARDWARE=0`. C34 встановлено firmware-only, але не пройшов runtime приймання. C33 пасивний runtime capture зафіксував Alerts `httpCode=-1`, `GET=10 411 ms`, **0 Б** і `maxBlock=11 960 Б`; наступні Alerts/weather пройшли fail-closed preflight. У 5-хвилинному та 120-секундному пасивних знімках Soft WDT не спостерігався. Повні деталі та межі: [звіт](../stages/STAGE-8C.34-REPORT.md).

**Stage 8C.33 — HomeView та щоденна Хвилина мовчання.** Native: **594 перевірки PASS**; UBSan: **594 PASS**; `test_host_runner_headers.py`: **3/3 PASS**. Охоплено вирівнювання заголовка, зелений підтверджений відбій, екран 09:00, його статичний повторний кадр, Kyiv local time та переривання тривогою. ESP8266 Core 3.1.2 / PlatformIO 4.2.1 / ESP-12E target build: **PASS**, firmware **636,880 Б**, SHA-256 `63a47ee2eb73e7ca23f60643c3b7738dddb7becf6ee38f0a362fd62c1b5317be`; app slot **632,723/1,044,464 Б**, IRAM **28,915/32,768 Б**, static DRAM **45,504 Б** + `.noinit` **56 Б**. LittleFS readback **11/11**, SHA-256 `14d66b22275cf7bc6aa034ff7e0109a903755b3ead213dd1c79b308b7b2c1e48`. Public gate=0; C33 не встановлювали. Деталі й обмеження: [звіт](../stages/STAGE-8C.33-REPORT.md).

**Stage 8C.29 — LocalAdmin request cancellation.** Приватні C29 firmware gate=1 і LittleFS встановлені за окремими дозволами та пройшли esptool digest readback. Повні pre-firmware Flash backups збігаються (**4 194 304 Б**, SHA-256 `5cf41185…`). UART після запуску підтвердив Alerts.in.ua HTTP 200, активний свіжий стан UID 12 і прийняття Open-Meteo chunked-відповіді (996 Б, decoded). Виміряна максимальна пауза малювання — **5,25 с**. TLS LocalAdmin перевіряється, але read-only GET `/api/settings` та `/api/status` завершилися тайм-аутом без HTTP-відповіді; успішного POST і візуального приймання повного циклу після C29 немає. Public gate=0; TFT CS, відновлення та soak відкриті. [Звіт](../stages/STAGE-8C.29-REPORT.md).

**Stage 8C.28 — семантична навігація.** Активний розділ синхронізується з `location.hash` під час завантаження та після hashchange, включно з browser back/forward; сторонній hash знімає виділення. Native/UBSan та target build — у [звіті](../stages/STAGE-8C.28-REPORT.md). Gate=0; пристрій не змінювали.

**Stage 8C.27 — актуальний стан адмінки.** LocalAdmin оновлює `/api/status` щохвилини лише у видимій вкладці та робить негайний запит при поверненні у фокус. Автооновлення мовчазне для screen reader; діагностична сторінка зберігає ручне оновлення. Перевірено синтаксис обох скриптів і три сценарії таймера. Native/UBSan та target build — у [звіті](../stages/STAGE-8C.27-REPORT.md). Gate=0; на пристрій не записували.

**Stage 8C.26 — обмежені запити LocalAdmin.** Запити налаштувань і діагностики мають 8-секундний клієнтський дедлайн, `cache: no-store` та окреме повідомлення про тайм-аут. Timeout охоплює також читання JSON тіла; діагностична кнопка гарантовано повертається в активний стан. Результати синтаксичної перевірки, native/UBSan і target build наведені у [звіті](../stages/STAGE-8C.26-REPORT.md). Gate=0; фізичний пристрій не змінювався.

**Stage 8C.25 — один HomeView розклад.** Прибрано мертвий 30-хвилинний таймер логотипа та дубльований планувальник нагадувань про тривогу; єдиним джерелом повноекранної ротації лишився `HomeViewScreenSchedule`. У тестах закріплено Головну до першої картки, погоду на 60–70-й секунді та логотип у наступному рівному слоті. Native й UBSan: 557/557; ізольований PlatformIO: 2/2; target build PASS, LittleFS readback 11/11. Gate=0, фізичної перевірки й запису Flash не було; `HTTPClient::GET()` лишається синхронним. [Звіт](../stages/STAGE-8C.25-REPORT.md).

**Stage 8C.24 — помітна айдентика й доступні локальні екрани.** Знак коледжу на Головній збільшено з 22 до 32 px; актуальний повноекранний рендер додано до read-only галереї LocalAdmin як автоматичну заставку. Діагностика підтримує системні світлу/темну палітри, збільшений текст, 44 px кнопку, семантичні пари назва/значення та high-contrast/forced-colors режими. Native і UBSan: 557/557; PNG і LittleFS staging тести: 3/3 кожні; тести ізольованого PlatformIO: 2/2; JS обох сторінок синтаксично перевірено. ESP8266 target build PASS: firmware 635 360 Б, app slot 631 211/1 044 464 Б, IRAM 28 915/32 768 Б, static DRAM 45 456/81 920 Б; LittleFS readback 11/11. Gate=0; C24 не встановлено; `HTTPClient::GET()` лишається синхронним. [Звіт](../stages/STAGE-8C.24-REPORT.md).

**Stage 8C.23 — HTTP response policy, native/UBSan/target PASS.** Додано 27 native cases і спільну політику HTTP status, Content-Length, close-delimited, chunked, identity encoding, межі тіла та Age для Alerts.in.ua/Open-Meteo. Повні `./run-native-tests.sh` і `./run-ubsan-tests.sh`: 555/555 кожний. ESP8266 firmware 634 544 Б, SHA-256 `6296f171fbbd532e38f1c82c74030e95b2dc671b637b62786aa17eea9e864b7a`; app slot 630 387/1 044 464 Б; IRAM 28 915/32 768 Б; static DRAM 45 440 Б + 56 Б `.noinit`; LittleFS readback 10/10, SHA-256 `8fd0b2f67fee078846966d352ab595fe974b3537185f0b95590846940eb449e8`. Gate=0; плата не змінювалась. `HTTPClient::GET()` лишається синхронним. [Звіт](../stages/STAGE-8C.23-REPORT.md).

**Stage 8C.22 — native, UBSan and target PASS.** `./run-native-tests.sh` пройшов: 528 перевірок; `status-only update stays within footer` пройшов, footer-only update записав 10 611 пікселів і точно збігся з повним рендером. `./run-ubsan-tests.sh`, 6 LocalAdmin secret-wiping tests і 4 CA bundle tests пройшли. Target firmware 634 128 Б (`b73038df…`), app slot 629 971/1 044 464 Б, IRAM 28 915/32 768 Б, static DRAM 45 440 Б + 56 Б `.noinit`; LittleFS 10/10, SHA-256 `11d85227…`. Gate=0; Flash не записували. `HTTPClient::GET()` синхронно блокує прикладний `loop()` у DNS/TCP/TLS/HTTP фазах; дедлайни обмежують блокування, але не оновлюють екран під час запиту. [Звіт](../stages/STAGE-8C.22-REPORT.md).

**Stage 8C.21 — target build PASS; hardware observation open.** Виправлено повторне скидання таймера при відновленні свіжості того самого активного сигналу. Цільовий native regression: 75 runtime checks passed. ESP8266 Core 3.1.2 target build, `size`, LittleFS build і 10/10 allowlisted-file readback пройшли; public gate=0. Повноекранні слоти на платі після C21 ще не перевіряли; Flash не записували. [Report](../stages/STAGE-8C.21-REPORT.md).

**Stage 8C.20 — target build PASS; board/browser check open.** 634 176 Б firmware (`4bae6f61…`), 630 019/1 044 464 Б app slot, 28 915/32 768 Б IRAM, 45 440 Б static DRAM + 56 Б `.noinit`; LittleFS 1 024 000 Б, SHA-256 `dcd04d51…`, readback 10/10. `/diagnostics` embedded in PROGMEM; it can render counters without replacing the private LittleFS. Public build gate remains 0. Host suites not run; no Flash writes. [Report](../stages/STAGE-8C.20-REPORT.md).

**Stage 8C.19 — target build PASS; runtime UI/device check open.** 629 696 Б firmware (`261f2bf4…`), 625 539/1 044 464 Б app slot, 28 915/32 768 Б IRAM, 45 424 Б static DRAM + 56 Б `.noinit`; LittleFS 1 024 000 Б, SHA-256 `69b75460…`, readback 10/10. `/api/status` має показувати performance counters і фазові таймінги в панелі LocalAdmin. Host suites не запускали, UI на браузері/платі не спостерігали, Flash не записували. [Звіт](../stages/STAGE-8C.19-REPORT.md).

**Stage 8C.18 — target build PASS; valid-CSRF POST device check open.** 628 896 Б firmware (`1b5f8887…`), 624 747/1 044 464 Б app slot, 28 915/32 768 Б IRAM, 45 264 Б static DRAM + 56 Б `.noinit`; LittleFS readback 10/10, SHA-256 `d3d75050…`. Додано безсекретний serial trace відповіді й закриття POST `/api/settings`. Тестові набори не запускали, Flash не записували. [Звіт](../stages/STAGE-8C.18-REPORT.md).

**Stage 8C.17 — target build PASS; device visual check open.** 628 416 Б firmware (`2fe92f5b…`), 624 267/1 044 464 Б app slot, 28 915/32 768 Б IRAM, 45 064 Б static DRAM + 56 Б `.noinit`; LittleFS readback 10/10, SHA-256 `7e073a84…`. College Logo розширено до 240×240; тестові набори й Flash write не виконували. [Звіт](../stages/STAGE-8C.17-REPORT.md).

**Stage 8C.16 — target build PASS; device timing capture open.** 628 704 Б firmware (`75825c60…`), 624 555/1 044 464 Б app slot, 28 915/32 768 Б IRAM, 45 144 Б static DRAM + 56 Б `.noinit`; LittleFS readback 10/10, SHA-256 `638309fb…`. Додано безсекретні таймінги `GET`, body, close і total для Alerts.in.ua та Open-Meteo. Нових вимірів із пристрою ще немає. Host suites не запускали; Flash не записували. [Звіт](../stages/STAGE-8C.16-REPORT.md).

**Stage 8C.15 — target build PASS; device POST open.** 628 528 Б firmware (`a4e558c8…`), 624 371/1 044 464 Б app slot, 28 915/32 768 Б IRAM, 45 080 Б static DRAM + 56 Б `.noinit`; LittleFS readback 10/10. Прибрано зайвий ACK wait в LocalAdmin. POST з чинним CSRF і зовнішні блокування не перевіряли; пристрій не прошивали. [Звіт](../stages/STAGE-8C.15-REPORT.md).

**Stage 8C.14 — target build PASS; render/runtime QA open.** ESP8266 build успішна: 628 560 Б firmware, 624 403/1 044 464 Б app slot, 28 915/32 768 Б IRAM, 45 080 Б static DRAM + 56 Б `.noinit`; LittleFS 1 024 000 Б, readback 10/10. Перевірка маски коледжу пройшла. Host suites і фізичний пристрій не перевіряли. Попередній hardware capture лишається доказом мережі лише для C13: Alerts max 5 304 ms, weather max 3 296 ms, draw-gap max 5 205 ms. [Звіт](../stages/STAGE-8C.14-REPORT.md).

**Stage 8C.13 — target build PASS; runtime/render QA open.** `./build-candidate.sh` compiled gate=0 firmware 627,568 B (`f272c9e4…`), with 44,976 B static DRAM plus 56 B `.noinit`; LittleFS readback 10/10. HomeView-first display policy keeps a compact active-warning capsule and shows the full warning for 10 seconds on a new/current-state change, then every 10 minutes. Alerts.in.ua cadence and fail-closed clear semantics are unchanged. Host tests, visual review and device operations were not run. Build log (локальний файл, не публікується), [report](../stages/STAGE-8C.13-REPORT.md).

**Stage 8C.12 — Alerts.in.ua, погода, малий знак і LocalAdmin GET підтверджені на платі; valid-CSRF POST зависає.** Named-curve P‑256 пара виправила BearSSL error 41; приватний LittleFS записаний за `0x300000` і readback-verify PASS. Після звичайного RESET firmware оголосила `https://192.168.0.122/`; Alerts отримав HTTP 200/TLS=1, прогноз декодувався і кеш його прийняв. GET головної сторінки повернув HTTP 200/28 151 Б і збігся байт-у-байт із LittleFS. `/api/settings` повернув HTTP 200/321 Б, валідний JSON і CSRF-маркер (значення не записано). POST без CSRF або з хибним CSRF повернув 403; valid-CSRF POST завис без відповіді. Після no-op GET підтвердив незмінні settings/revision. Нова публічна збірка пройшла, але на плату не записувалася; POST/save все ще відкритий. Browser trust теж відкритий; публічний gate=0. Встановлення (локальний файл, не публікується), LocalAdmin (локальний файл, не публікується), логотип (локальний файл, не публікується), [звіт](../stages/STAGE-8C.12-REPORT.md).

**Stage 8C.12 — partial target service verification PASS; full device qualification open.** Native/UBSan 522/522 each, Python 47/47 plus 9/9 LocalAdmin/header checks, public ESP8266 build and 10-file LittleFS readback passed. User-authorized private firmware-only write at 0x000000 passed esptool digest verification; LittleFS was not rewritten. On the board, Alerts.in.ua returned HTTP 200/TLS=1 and UID 12 was accepted as Active/Red. Open-Meteo returned HTTP 200 with chunked framing; MFLN 4096 passed, 996 bytes completed and decoded, cache accepted=1. See hardware serial follow-up (локальний файл, не публікується). Source gate remains `GD_VERIFIED_HARDWARE=0`. TFT CS, restore test and long soak remain open. [Звіт](../stages/STAGE-8C.12-REPORT.md).

**Stage 8C.10 — історичний SOURCE CANDIDATE ONLY, замінений Stage 8C.12.** Тодішній MFLN handshake fix і погодний serial log описані у [звіті](../stages/STAGE-8C.10-REPORT.md); стан цільової перевірки та chunked-відповіді наведено вище.


**Stage 8C.5 — SOURCE NOT APPROVED.** Приватний first-install Loader та Unified Recovery із підписаним firmware-only OTA; публічні профілі лишаються заблокованими. Нова локальна компіляція: `python3 tools/first_install.py build --factory-zip PATH`. Фізичні дії лише окремо після перевірки build і прийняття ризику Wi-Fi-only. [Звіт](../stages/STAGE-8C.5-REPORT.md). Попередні записи нижче історичні.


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


**Stage 8A.W3.3 — актуальний source candidate, NOT APPROVED.** RAM-only image admission; локальний RSA-підпис маніфесту та pin SHA-256, без запису Flash. Main W1 незмінний. 77 нових Native/UBSan checks кожний, 13 нових Python tests. Цільова компіляція W3.3 BLOCKED_TOOLCHAIN; потрібна збірка на Mac через `python3 tools/build_wifi_admission.py`. Див. [звіт](../stages/STAGE-8A.W3.3-REPORT.md). Нижче — історичні записи.


**Stage 8A.W3.2 — історичний source candidate, NOT APPROVED.** Build-only wrapper підготовлено, 12 нових host-тестів пройдено; target build BLOCKED_TOOLCHAIN. Main W1 та Loader W3.1 runtime незмінні. Див. [звіт](../stages/STAGE-8A.W3.2-REPORT.md). Нижче — історичні записи.


**Stage 8A.W3.1: окремий діагностичний ESP8266 Loader у `migration-loader/`, приватний AP і read-only status; запис/OTA не реалізовано. SOURCE NOT APPROVED; main W1 / hardware gate 0. Див. [звіт](../stages/STAGE-8A.W3.1-REPORT.md).**


**Поточний пакет — Stage 8A.W3 Migration Preflight, SOURCE NOT APPROVED (2026-12-04).** Основна прошивка без змін, версія W1. Модель SmallTV-Ultra і версія Ultra-V9.0.50 підтверджені наданою відповіддю /v.json. Offline preflight реалізовано; Python 49/49. Loader, OTA, перенесення LittleFS і відновлення не реалізовані. Див. [STAGE-8A.W3-PREFLIGHT-REPORT.md](../stages/STAGE-8A.W3-PREFLIGHT-REPORT.md).


**Поточний source candidate — Stage 8A.W1 Wi-Fi-first, NOT APPROVED (2026-12-04).** Див. [STAGE-8A.W1-REPORT.md](../stages/STAGE-8A.W1-REPORT.md). Native/UBSan 449 кожний, Python 39; ESP8266 build заблоковано через відсутність PlatformIO. OTA не реалізовано, hardware gate 0. Нижче — історичні записи попередніх етапів.


**Актуальний етап — Stage 8A.2 Hardware Discovery, BLOCKED: цей macOS host не бачить USB-пристрій чи USB-UART порт. Firmware Stage 8A.1 залишається NOT APPROVED. Див. STAGE-8A.2-HARDWARE-DISCOVERY-REPORT.md.


**Історичний етап — Stage 7C (Reliability & Safety), source candidate, НЕ схвалено для встановлення.** Нативні перевірки пройшли, але цільова компіляція заблокована через відсутність PlatformIO. Попередні показники пам’яті, хеші та звіти Stage 7B нижче є історичними, не результатами Stage 7C. Бінарники Stage 7B навмисно вилучено з нового пакета; вони залишаються в оригінальному архіві. Див. [STAGE-7C-REPORT.md](../stages/STAGE-7C-REPORT.md).

Дата актуального прогону: 2026-11-29. Усі артефакти Stage 7B — кандидати, не схвалені для встановлення. Цільова компіляція пройшла на PlatformIO профілі ESP-12E / 4M1M; фізична плата не перевірена.

## Stage 8A.2 — Hardware Discovery (2026-12-02)

- USB inventory: лише дві вбудовані USB-шини; IOUSBHostDevice і USB serial port відсутні. VID/PID не отримано. Порт не відкривався, команди пристрою не надсилалися.
- Повторна перевірка 2026-12-04 перед Windows handoff: результат той самий; зовнішній USB пристрій і USB-UART порт не з’явилися.
- Повторний inventory о 15:05 EET: результат без змін; зовнішній USB device та USB-UART вузли відсутні.
- Локальний esptool.py v3.0 / pyserial 3.5: version та довідка пройшли; chip_id/flash_id/read_flash до пристрою не запускалися.
- Factory-backup verifier offline tests: 7/7 PASS. Реального backup немає; фізичний Flash size невідомий, відновлення не тестувалося.
- Журнали: QA-usb-stage8A2-2026-12-02.log, QA-esptool-stage8A2-2026-12-02.log, QA-backup-verifier-stage8A2-2026-12-02.log.

## Stage 8A.1 — 2026-12-02

- Native C++11 434/434 і UBSan 434/434; Python 39/39; HTTP/offline Chromium DOM 22/22; patch regression PASS.
- Цільову ESP8266-компіляцію виконано двічі, з локальним clean між збірками. Firmware SHA збігається; LittleFS пройшов byte-for-byte readback для всіх 6 файлів.
- Firmware: 568,240 Б, SHA-256 ec7c2d947fd475e5a6d373d2605129e34d524e4f48fbbbf1d7cdf21509037f95. IRAM 28,915/32,768 Б; статична DRAM 43,384 Б плюс .noinit 56 Б; LittleFS 1,024,000 Б.
- Фізичний пристрій, Flash, GPIO, browser TLS, живий DNS/TLS і watchdog не перевірялися. Candidate NOT APPROVED; GD_VERIFIED_HARDWARE=0.
- Подробиці й журнали: STAGE-8A.1-REPORT.md та QA-*-stage8A1-2026-12-02.log.

## Stage 8A — базова перевірка 2026-12-02 (історично)

- Native/UBSan: 434 перевірки в кожному режимі, PASS. Python 28/28, HTTP/offline DOM 22/22. Target build BLOCKED (PlatformIO відсутній). Див. STAGE-8A-REPORT.md і QA-*-stage8A-2026-12-02.log.

## Stage 7C — 2026-12-02

- Нативні C++11: 410/410, включно з одним scoped probe та одним тестом очищення секретного буфера; `QA-native-stage7C-2026-12-02.log`.
- UBSan: 410/410, `QA-ubsan-stage7C-2026-12-02.log`.
- Python: 28/28, `QA-python-stage7C-2026-12-02.log`.
- HTTP/offline DOM Chromium: 22/22, `QA-web-stage7C-2026-12-02.log`. Це хостова демонстрація, не реальний HTTPS пристрою.
- ESP8266: BLOCKED (PlatformIO відсутній), `QA-target-stage7C-2026-12-02.log`. Нових `.bin` немає.
- Live API, апаратне тестування, фактичне зношення Flash, піковий heap та відновлення живлення не перевірені.

## Результат збірки та пам’яті

- `firmware.bin`: 566,448 Б; SHA-256 `c028cdef42caf88779f8342b58bfd6e329cff4305014660f585c42dbda15646b`.
- Flash-секції лінкера: 562,303 / 1,044,464 Б; залишок профільного слота — 482,161 Б. Це не підтверджує OTA-сумісність фізичного пристрою.
- IRAM: 28,915 / 32,768 Б; залишок — 3,853 Б.
- Статичні DRAM-секції: 43,236 / 81,920 Б; `.noinit` — ще 56 Б. Runtime heap під Wi-Fi/TLS не виміряний.
- LittleFS образ: 1,024,000 Б; шість allowlist-файлів пройшли readback-звірку. Payload мітки часу нормалізовані, але SHA повного образу змінюється через timestamp кореня `mklittlefs`.
- Повторювана команда: `PLATFORMIO_CORE_DIR=/private/tmp/geekdesk-platformio-core PIO=/private/tmp/geekdesk-platformio-venv/bin/pio ./build-candidate.sh`. Скрипт виконує лише локальну збірку, size/buildfs та локальну валідацію; цілей запису в ньому немає.
- `pio run -t clean` після повної збірки й наступний повторний target build дали однаковий firmware SHA-256; логи: `QA-target-stage7B-clean-ukrainealarm-2026-11-29.log` і `QA-target-stage7B-repeat-ukrainealarm-2026-11-29.log`.

## Автоматизовані перевірки

- 358/358 нативних C++11 перевірок пройшли з `-Wall -Wextra -Werror -pedantic` (`QA-native-stage7B-ukrainealarm-2026-11-29.log`). Сюди входять 77 UkraineAlarm decoder/service перевірок, 29 host fake-LittleFS перевірок, пріоритет попередження, partial rendering, persistence та runtime.
- 358/358 перевірок пройшли під UBSan (`QA-ubsan-stage7B-ukrainealarm-2026-11-29.log`).
- 28/28 Python unit-тестів пройшли (`QA-python-stage7B-ukrainealarm-2026-11-29.log`), зокрема mock-only UkraineAlarm HTTP/catalog перевірки, CA archive, LittleFS staging і factory-backup verifier.
- 22/22 HTTP/offline DOM перевірки пройшли (`QA-web-stage7B-ukrainealarm-2026-11-29.log`). Вони не моделюють BearSSL або UI на ESP8266.
- Live Open-Meteo відповідь пройшла host-декодер; це не тест TLS адаптера на платі.

## UkraineAlarm live gate

За рішенням користувача адаптер Alerts.in.ua замінений на UkraineAlarm API v3. Офіційний SDK описує `regionId` як рядок, `GET /api/v3/regions` як вкладений каталог `states`, а scoped alerts відповідь як список моделей `AlertRegionModel` із `activeAlerts`. Код підтримує обмежений непрозорий рядковий ID, але конкретний ID Запорізької області ще не підтверджений.

Один read-only `GET /api/v3/regions` через прихований prompt завершився HTTP 403. Тіло відповіді не читалося й не передавалося декодеру; `/api/v3/alerts/{regionId}` не викликався. Причина 403 та валідність ключа невідомі. Ключ не записано до проєкту чи QA-журналу. Виробниче зіставлення лишається порожнім: опитування вимкнене, активність і відбій не підтверджуються, UI показує Unknown. Журнал: `QA-live-ukrainealarm-stage7B-2026-11-29.log`.

## Неперевірене на обладнанні

Фізичні ESP/Flash ID, GPIO, TFT CS (GPIO15 у профілі збірки проти GND у реверс-інжиніринговому описі), розмітка Flash, резервна копія заводської прошивки, відновлення, runtime heap, мережеві затримки, watchdog, браузерний TLS та фактична поведінка LittleFS не перевірені. `GD_VERIFIED_HARDWARE=0`. Пристрій не читали й не записували; не виконували upload, uploadfs, erase, write чи OTA.

Інструментарій: Python 3.13.3, PlatformIO Core 6.1.18, espressif8266 4.2.1, Arduino ESP8266 Core 3.1.2, Xtensa GCC 10.3.0, TFT_eSPI 2.5.43, ArduinoJson 6.21.5, Apple clang 21.0.0, pkgconf 3.0.11, json-c 0.19, Playwright 1.56.0 і Chromium з ізольованих `/private/tmp` середовищ. Версійний знімок: `QA-toolchain-stage7B.log`.

## Історичні QA-знімки

Нотатки Stage 2–7A нижче описують стан на момент кожного етапу. Твердження про відсутність PlatformIO чи firmware.bin належать історичному Stage 7A та замінені результатами Stage 7B.

Stage 2: 70 нативних C++11 перевірок (27 попередніх + 43 нові). Компілятор із -Wall -Wextra -Werror -pedantic. Нативні тести не перевіряють точність NTP/DST, транспортний TLS, фактичні тайм-аути, апаратне PWM, рендеринг, веббраузери або firmware.bin. HTML-прототип статичний. Фізичний пристрій не змінено. PlatformIO та вихідний 0.1.0 недоступні.

## Stage 3
91 нативна перевірка: 27 alert + 43 core + 21 display. Повторна компіляція всіх наборів із C++11 та -Wall -Wextra -Werror -pedantic. Перевірено рівність пікселів часткового та повного рендерів для сценаріїв у tests/display_test.cpp, межі координат, незмінний кадр (0 записів пікселів), ніч, попередження та застарілі дані. Для зміни 10:21 → 10:22 — 5360 записів пікселів з урахуванням перекриття очищення/гліфа; це не час SPI та не кількість унікальних пікселів. Об'єкт рендерера 288 байтів на хості, власний рядковий буфер 160 байтів, маски й метадані 40800 байтів при нативному вирівнюванні. RAM/Flash ESP8266 не виміряні. На першому рендері виявлено накладання тире; виправлено комірки та повторно перевірено. PNG оглянуто візуально. Піктограми залишаються простими власними, а не Apple SF Symbols. Повний погодний екран, провайдери та фактичне підключення TFT не реалізовані. Немає firmware.bin. Фізичний пристрій не змінювався.

## Stage 4
43 нові погодні перевірки, 134 загалом (27 + 43 + 21 + 43), всі пройшли. C++11 з -Wall -Wextra -Werror -pedantic. Окремий UBSan-прогін 43 погодних перевірок без помилок (QA-weather-ubsan.log). Синтетичний JSON, не захоплена реальна відповідь; живий запит з поточного середовища недоступний. Виміряно на хості: WeatherSample 128 Б, WeatherCache 168 Б, ScreenRenderer 472 Б (включно з 160 Б рядкового буфера); 9657 Б додаткових гліфів з метаданими. Це не значення RAM/Flash ESP8266. JSON input/doc до 4096 Б кожен — бюджет, а не виміряне пікове використання. Перевірено перехід погода → тривога → погода, пріоритет уночі, рівність пікселів після повернення, незмінний кадр 0 записів, межі координат, екстремальні температури, невідомий локальний час, null ймовірність, відмови та зміна міста. Візуально оглянуто PNG, усунено грубу ступінчастість градієнта і втрату відчутної температури при одночасно stale/unknown. Іконки власні спрощені, не SF Symbols. PlatformIO, фізична перевірка, початковий архів 0.1.0, реальний API, ArduinoJson adapter, TLS, OTA, 72h soak — не перевірено. Не прошивати.

## Stage 5
Нативний C++11: 198 успішних перевірок (27 alert + 43 core + 25 display + 60 alerts API + 43 weather); 64 нові. Компіляція -Wall -Wextra -Werror -pedantic; окремі 60 перевірок з UBSan без діагностованих помилок. Синтетичні карти, не живий API. Тести охоплюють R/Y/P/N, невалідні символи та довжину, невідомі UID, територіальне розмежування, replay, дедлайни, відключення, HTTP 304/401/403/429/500, TLS metadata, відомий HTTP cache Age, partial/yellow TTL, пріоритет планувальника, відновлення історичного R та паритет рендерів. Вимірювання на хості: AlertMapDecoder 32 Б, AlertService 104 Б, DisplayRenderer 304 Б, ScreenRenderer 472 Б. Поточний метод complete() потребує зовнішнього буфера до 4096 Б; не вважати 32 Б усім споживанням HTTP. Галерею RGB565 оглянуто, усі шість екранів містять читабельні написи без обрізання для Запоріжжя. Не перевірено: реальний HTTPS, API-токен, повний офіційний каталог (UID міста кандидат 564), джерельна затримка, NTP, транспорт, Flash persistence, PlatformIO, ESP8266, GPIO, OTA, 72h soak. Початковий 0.1.0 недоступний. Не для встановлення.

## Stage 6
239 нативних перевірок (198 попередніх + 41 SettingsCore) пройдено. C++11 -Wall -Wextra -Werror -pedantic. 13 loopback HTTP та 7 офлайн DOM перевірок пройдено, див. QA-web.log. Перевірено валідацію до звуження типів, неавторизовані запити, CSRF, Origin, помилковий пароль, конфлікт ревізії, no-op, logout, модель нічного часу, відмову persistence, UTF-8, територію, введення координат, скидання форми, попередній перегляд, мінімальну яскравість тривоги, 390 px без горизонтального overflow та відсутність JS page errors у DOM-тесті. Пряма навігація Chromium була заблокована адміністратором середовища, тому HTTP та DOM тестувалися окремо. Скриншоти — офлайн Chromium. Немає end-to-end Safari/Chrome, реального ESP8266, LittleFS, TLS, Wi-Fi, OTA, реальних API, початкового 0.1.0 та 72h soak. Фізичний пристрій не змінювався.

## Stage 7A — історичний статус
282 нативні C++11 перевірки (239 попередніх + 43 Runtime), суворі попередження, 43 Runtime з UBSan. Повторно пройдено 20 HTTP/офлайн DOM-перевірок демо (QA-web-stage7.log). POSIX DST для Києва: spring skip та autumn repeat; не ESP8266. QA-toolchain.log фіксує невдалу спробу інсталяції PlatformIO, build-candidate.sh завершується з BLOCKED. Немає firmware.bin, цільової компіляції, виміряного RAM/Flash, перевірки ArduinoJson/TFT/HTTP SDK, живих API, UART/recovery, OTA чи апаратних тестів. Не прошивати.

## Stage 7B
Цільова збірка і LittleFS образ пройшли на профілі `esp12e` з 4M1M linker script. Поточний кандидат має 563,280 Б і SHA-256 `6f24f1788d95c9128cee81de73803275b93026538cd37ebdbbe6bdd781c1a6ac`; Flash-секції становлять 559,127/1,044,464 Б, IRAM — 28,915/32,768 Б, статичні `.data` + `.rodata` + `.bss` — 42,916 Б, `.noinit` — 56 Б, LittleFS — 1,024,000 Б. Повна збірка та чисте перебудування після очищення provisioning JSON-буфера дали той самий firmware hash. Це метрики профілю, не перевіреної плати й не вільного heap. Пройшли 338 нативних, 338 UBSan, 23 Python і 22 HTTP/DOM перевірки; 29 host fake-filesystem перевірок охоплюють двослотове сховище. Host-фільтр за поточною IPv4 адресою додано після перегляду коду; живий DNS-rebinding тест на пристрої не проводився. Live Alerts.in.ua запити 2026-11-28 та 2026-11-29 повернули 403; карти не декодовано й актуальний стан тривоги не визначено.

Збірка перевіряє компіляцію та вибрані секції; заголовок і розмір `.bin` перевірено, але повний формат образу/OTA не валідовано. Автоматичний hardware gate блокує GPIO, дисплей, Wi-Fi і LittleFS, доки не буде верифіковано плату та 4 MB Flash. Не перевірено: ESP TLS і локальний HTTPS браузер на платі, фактичну поведінку мережевих тайм-аутів/watchdog, runtime heap, фізичний backup/recovery та запуск. Кандидат не схвалений для встановлення.

## Stage 8C.4
Host tools 108/108 (10 new), CLI loopback install 406 / restore 889 using actual factory ZIP and synthetic signed candidates/FS. No hardware access. Native/UBSan not rerun; firmware unchanged. See QA-client-stage8C4.log, QA-tools-stage8C4.log and QA-client-integration-stage8C4.log.
