Warning: truncated output (original token count: 12262)
Total output lines: 209

# Журнал змін

**Stage 8C.25 — один HomeView розклад.** Прибрано невикористаний 30-хвилинний таймер логотипа й окремий планувальник нагадування про тривогу. Тести тепер перевіряють тільки фактичний рівний 200-секундний цикл із Головною між десятисекундними картками погоди, логотипа й повноекранної тривоги. Native/UBSan: 557/557; ESP8266 target build і LittleFS readback 11/11 пройшли. Gate=0; C25 не встановлено. [Звіт](STAGE-8C.25-REPORT.md).

**Stage 8C.24 — помітна айдентика й доступні локальні екрани.** Знак коледжу на Головній збільшено з 22 до 32 px; актуальний повноекранний рендер додано до read-only галереї LocalAdmin як автоматичну заставку. Діагностика підтримує системні світлу/темну палітри, збільшений текст, 44 px кнопку, семантичні пари назва/значення та high-contrast/forced-colors режими. Native і UBSan: 557/557; PNG і LittleFS staging тести: 3/3 кожні; ізоляція PlatformIO: 2/2; JS обох сторінок синтаксично перевірено. ESP8266 target build PASS: firmware 635 360 Б, app slot 631 211/1 044 464 Б, IRAM 28 915/32 768 Б, static DRAM 45 456 Б; LittleFS readback 11/11. Gate=0; C24 не встановлено; `HTTPClient::GET()` лишається синхронним. [Звіт](STAGE-8C.24-REPORT.md).

**Stage 8C.23 — спільна fail-closed політика HTTP-відповідей.** Alerts.in.ua та Open-Meteo використовують один перевірюваний C++ helper для HTTP status, `Content-Length`, close-delimited і chunked фреймування, `Content-Encoding`, розміру тіла та `Age`. Додано 27 native checks; повні native і UBSan набори пройшли по 555 перевірок, ESP8266 target build і LittleFS readback 10/10 пройшли. Встановлений алгоритм опитування, TLS і fail-closed відбій не змінені. Синхронний `HTTPClient::GET()` лишається блокуючим. Gate=0, плату не змінювали.

**Stage 8C.22 — footer-only repaint.** Розділено порівняння основних погодних даних і нижнього статусу. Застарівання погоди або зміна статусу тривоги не запускає повне перемальовування погодного екрана; нижня смуга лишається pixel-exact після оновлення. Native: 528 перевірок; ESP8266 target build і LittleFS readback 10/10 пройшли. На плату не записували.

**Stage 8C.21 — HomeView cadence recovery.** Перепідтвердження тієї самої активної тривоги після тимчасово застарілого стану більше не перезапускає таймер повноекранних карток. Рівна 200-секундна послідовність і 10-секундне вікно картки лишаються; новий сигнал або підтверджена зміна рівня/стану як і раніше негайно показує повноекранне попередження. Додано цільову регресійну перевірку. Target build PASS; на плату не записували.

**Stage 8C.20 — firmware-hosted diagnostics.** Додано окрему сторінку `https://<ip>/diagnostics`, вбудовану в програмну flash-пам’ять. Вона читає `/api/status` вручну/при відкритті, тому не вимагає оновлення LittleFS і не зачіпає Wi‑Fi, Alerts-токен чи сертифікати. HTML зберігається в PROGMEM, а HTTPS-відповідь надсилається блоками по 192 Б, щоб не додавати сторінку до статичної RAM. Target build PASS; пристрій не оновлювали.

**Stage 8C.19 — runtime performance diagnostics.** `/api/status` передає накопичений максимум розриву між кадрами та циклів тривоги, погоди й LocalAdmin, а також фази останніх Alerts.in.ua/Open-Meteo запитів. Чутливі дані не додаються; мережевий графік і fail-closed правила не змінювались. Gate=0 target build і LittleFS readback пройшли. Вимірювання нової версії на пристрої ще немає.

**Stage 8C.18 — LocalAdmin POST diagnostics.** Для POST `/api/settings` друкується лише статус, кількість байтів, прийнятих локальним TLS API, завершеність відповіді та тривалість обробки/закриття. Тіло й секрети не журналюються. Gate=0 target build і LittleFS readback пройшли; POST на платі не перевіряли.

**Stage 8C.17 — full-screen College Logo.** Знак коледжу збільшено до 240×240, без тексту та зайвих елементів; збережено оригінальну денну синьо-золоту палітру, приглушений нічний варіант і нижній alert-status pill. Він входить у рівну ротацію C14; HomeView лишається основним. Gate=0 target build і LittleFS readback 10/10 пройшли; фізичний екран не змінювали.

**Stage 8C.16 — мережеві таймінги.** Для Alerts.in.ua та Open-Meteo окремо логуються час `HTTPClient::GET()` (DNS/TLS/заголовки), читання тіла, закриття та повна транзакція. Лог не містить секретів. Gate=0 target build і LittleFS readback 10/10 пройшли; даних із нової плати ще немає, а синхронний транспорт не змінився.

**Stage 8C.15 — LocalAdmin response timing.** Прибрано подвійну TLS ACK-очікувальну паузу: після запису відповіді виконується лише один `stop()` з рештою спільного 5-секундного бюджету. Невдалі ранні шляхи закривають socket коротким тайм-аутом замість стандартного очікування. Gate=0 target build пройшов; висновок про усунення valid-CSRF POST зависання потребує перевірки на платі.

**Stage 8C.14 — HomeView rotation.** Рівні 10-секундні слоти проходять кожні 3 хв 20 с: за тривоги — погода, логотип, повноекранна тривога; без тривоги — чергуються погода й логотип. HomeView залишається основним екраном між ними; нова або змінена підтверджена тривога перериває слот і показується одразу. Малий знак коледжу додано на Головну, погодну картку та капсулу тривоги оформлено стриманими системними кольорами. Gate=0 target build і LittleFS readback пройшли; рендер на реальному екрані та тестові набори не запускалися, апаратних операцій немає.

**Stage 8C.13 — HomeView-first presentation під час тривог.** Активний стан постійно видно у компактній картці; Головна лишається основним екраном. Повноекранне попередження показується 10 секунд при новому або зміненому підтвердженому стані та повторюється раз на 10 хвилин. Оновлення Alerts.in.ua триває незалежно від відображення; відбій потребує свіжого підтвердженого `N`. Gate=0 target build пройшов; тестові прогони й апаратна перевірка не проводилися.

**Stage 8C.12 — LocalAdmin без пароля.** HTTPS доступ обмежено підмережею; перевіряються Host, точний Origin і CSRF. Named-curve сертифікат виправив запуск: GET головної сторінки й налаштувань повертають 200. POST без/з неправильним CSRF відхиляється 403, а valid-CSRF POST зависає без HTTP-відповіді; no-op лишив settings/revision незмінними. Source скорочує шлях `Unchanged`, але фізично не встановлювався й не довів виправлення. Публічна збірка 626,864 Б пройшла; gate=0. Приватні PEM і `/local.json` лишаються тільки в приватному LittleFS.

**Stage 8C.12 — айдентика коледжу.** Додано статичну заставку на 8 секунд після першої хвилини роботи, потім раз на 30 хвилин. Під час тривоги повний екран блокується; малий знак видно у вільному верхньому правому куті — користувач підтвердив його на платі. Native/UBSan 522/522 кожен; поточна публічна збірка 626,864 Б, LittleFS 10/10, gate=0. Логотип лишився незмінним у diagnostic firmware для LocalAdmin.

**Stage 8C.12 — Alerts.in.ua і погода перевірені на цільовій платі; повна кваліфікація відкрита.** Alerts HTTP 200/TLS=1 прийняв UID 12 як Active/Red. Open-Meteo HTTP 200 використав chunked transfer encoding; MFLN 4096 узгоджено, 996-Б тіло декодовано й прийняте кешем. Публічний source gate лишився 0. [Звіт](STAGE-8C.12-REPORT.md), [serial follow-up](QA-serial-stage8C12-hardware-followup.log).

**Stage 8C.11 — configurable UkraineAlarm scope (SOURCE CANDIDATE ONLY).** `/local.json` може задавати точний рядковий `ukraineAlarmRegionId`; відповідь має підтвердити region name і `State`, інакше вона лишається Unknown. Відсутній або некоректний ID / token вимикає лише alert polling, не Wi-Fi чи погоду. Weather зберігає Stage 8C.10 MFLN handshake fix. Host QA PASS; live API та target build залишаються відкритими. [Звіт](STAGE-8C.11-REPORT.md).

**Stage 8C.10 — історичний Open-Meteo MFLN handshake fix, замінений Stage 8C.12.** Погодний HTTP запит перейшов на HTTP/1.1 keep-alive, щоб перевірити `getMFLNStatus()` до від’єднання TLS клієнта. Пізніше live Open-Meteo відповів chunked; Stage 8C.12 прийняв обмежене тіло, декодував прогноз і перевірив його на ESP8266. [Звіт 8C.10](STAGE-8C.10-REPORT.md), [поточний звіт](STAGE-8C.12-REPORT.md).


**Stage 8C.5 — SOURCE NOT APPROVED.** Приватний first-install Loader та Unified Recovery із підписаним firmware-only OTA; публічні профілі лишаються заблокованими. Нова локальна компіляція: `python3 tools/first_install.py build --factory-zip PATH`. Фізичні дії лише окремо після перевірки build і прийняття ризику Wi-Fi-only. [Звіт](STAGE-8C.5-REPORT.md). Попередні записи нижче історичні.


**Stage 8C.3 — поточний SOURCE NOT APPROVED (partial).** Блокова сесія інсталяції та повернення до pinned factory image, повторний readback, RTC copy adapter; усі шість маршрутів запису заблоковано незмінним gate=0. Host rehearsal лише офлайн; actual sender/browser installer не завершено. Build-only `python3 tools/build_wifi_only.py --factory-zip PATH`. [Звіт](STAGE-8C.3-REPORT.md).

**Stage 8C.2 — поточний SOURCE NOT APPROVED (partial).** DIO / 4 MiB / 40 MHz, pinned offline factory ZIP, оцінка переходу 4M3M→4M1M, авторизований read-only post-Loader export кандидатної старої FS. Build-only `python3 tools/build_wireless_deployment.py --factory-zip PATH`. Target BLOCKED_TOOLCHAIN; physical write/activation та network write routes DISABLED. Повна передміграційна копія й незалежне відновлення відсутні. [Звіт](STAGE-8C.2-REPORT.md).

**Stage 8B.7 — історичний SOURCE NOT APPROVED.** Product Design Review: аудит Faces, попереджень і вебпанелі; уточнений ритм Weather, композиція прогнозу, незалежне перемальовування модулів, mobile DOM/visual order і доступність довгого preview. Native/UBSan 563/563, Python 49+84, HTTP/DOM 58/58; 35 кадрів незмінні й 11 оновлені. Target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_product_review.py` з наявною Release Authority. [Звіт](STAGE-8B.7-REPORT.md), [галерея](design/preview.html). Фізичне встановлення заблоковано.

**Stage 8B.6 — історичний SOURCE NOT APPROVED.** Personalization: чотири Faces, основний та нічний вибір, ротація 2/4, GDS7/v2 із читанням v1, спільний Web Control Center. Native/UBSan 543, Python 49+84, HTTP/DOM 54/54, 36 незмінних + 10 нових кадрів. Target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_personalization.py`. [Звіт](STAGE-8B.6-REPORT.md), [галерея](design/preview.html). Фізичне встановлення заблоковано.


**Stage 8B.5 — історичний SOURCE NOT APPROVED.** Web Control Center: адаптивна macOS-inspired навігація, каталог прев’ю Digital/Weather, ніч/тривоги, незалежний знімок стану, контроль незбережених змін, збереження чернетки при конфлікті. Native/UBSan PASS, Python 49+84, HTTP/DOM 44/44. Target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_control_center.py` із наявною Release Authority. [Звіт](STAGE-8B.5-REPORT.md), [галерея](design/preview.html). 8B.6 — Personalization (Analog/Modular і реальний вибір Face). Фізичний запис заблоковано.

**Stage 8B.4.1 — історичний SOURCE NOT APPROVED.** HomeView-inspired GeekDesk Faces: Digital/Weather, спільний renderer 10 погодн…4262 tokens truncated…альний 0.1.0 не знайдено; це не збірка прошивки.

## Stage 3 — Display Integration Candidate (2026-11-28)
- Додано рендерер RGB565, маски гліфів Inter, адаптер-кандидат TFT_eSPI, фактичні нативні рендери 240 × 240.
- Часткове оновлення цифр, дати, погоди й статусу; нічний режим та пріоритет тривоги.
- 21 нова нативна перевірка, 91 загалом. Не для прошивання.

## Stage 4 — Weather (2026-11-28)
- Модель погоди, кеш, декодер Open-Meteo та кандидат ArduinoJson 6.
- Погодний екран, градієнт RGB565, нічний режим, спільний кеш годинника й погодного екрана.
- Захист від застарілих відповідей, неправильних одиниць/типів, зміни міста, прострочених годин; незалежні повідомлення stale/unknown.
- 43 нові нативні перевірки, 134 загалом; UBSan для 43 погодних перевірок.
- Реальна мережа, TLS та firmware.bin не перевірені. Не для прошивання.

## Stage 5 — Air Alert Integration Candidate (2026-11-28)
- Додано строгий декодер карти v2 та сервіс AlertService з перевіркою ідентичності запиту, UID, метаданих HTTP, дедлайну, меж тіла та локального часу отримання.
- Виправлено зникнення застарілого часткового/жовтого попередження, збережено червону тривогу до явного N.
- Червоні та бурштинові екрани, окремі stale-представлення; нативні PNG, регресійні тести планувальника і рендерера.
- Транспорт, токен, повний каталог, firmware build та апаратна перевірка залишаються відкритими. Не для прошивання.

## Stage 6 — Control Center (2026-11-28)
- Додано SettingsCore, перевірку UTF-8 та діапазонів, нічний розклад, ревізії й контракт атомарного сховища.
- Додано локальний Apple Settings-подібний вебінтерфейс українською та host-only демосервер, валідацію C++, сесію, CSRF, контроль Origin/Host, ліміти запитів.
- Додано попередній перегляд наявних RGB565-рендерів, світлу/темну тему, мобільну адаптацію.
- Неперевірене місто UID 564 недоступне для моніторингу; жодного автоматичного fallback до області.
- 41 нова нативна перевірка; 20 окремих HTTP/офлайн DOM перевірок. Апаратні дії залишаються заблокованими.

## Stage 7A — 2026-11-28
- Створено PlatformIO-кандидат, об’єднано ядра через Runtime, додано NTP/TZ, TFT/PWM, TLS і HTTP-кандидат, читання LittleFS.
- Виправлено свіжість погодного кешу після короткого перепідключення, додано вимкнення моніторингу без помилкового відбою.
- 43 нові нативні перевірки, включно з DST; цільова компіляція заблокована. Не для встановлення.

## Stage 7B — Firmware Integration Candidate (2026-11-28)
- Встановлено ізольований PlatformIO Core та додано ідемпотентний timeout shim для ESP8266 Arduino Core 3.1.2: абсолютний бюджет DNS/TCP/TLS handshake, forwarding `setTimeout()` до TLS-контексту й TCP socket, загальний дедлайн задачі через TLS handshake та HTTP I/O. Кожен блокувальний socket-виклик обмежено мінімумом із stream timeout та залишку активних дедлайнів; перевірка сертифікатів не послаблюється.
- Інтегровано LittleFS зі збереженням версійованих налаштувань у двох CRC32-слотах та відновленням із другого валідного запису; автоформатування вимкнене.
- Додано HTTPS/TLS 1.2 локальну панель з авторизацією, CSRF, перевіркою Origin, обмеженими запитами й без маршрутів OTA/завантаження файлів.
- Обмежено Host локальної панелі поточною IPv4 адресою пристрою та нормалізовано порт 443, щоб відхиляти сторонні DNS-імена та DNS rebinding.
- Уточнено українські підписи панелі: мережеві credentials задаються окремо, OTA недоступне, відсутність підтверджених даних тривоги не означає відбій.
- Додано окремі RAM-only TLS-сесії для двох API-хостів із максимальним абсолютним строком 10 хвилин; повторна перевірка сертифіката виконується на повному handshake після строку або перезапуску.
- Додано 29 host fake-LittleFS перевірок ротації слотів, відновлення після короткого запису та пошкодження; погодинні мітки прогнозу обчислюються за зсувом відповіді для координат; прев’ю годинника/ночі переведено на явний стан `unknown`. Повторно пройшли 337 нативних і 337 UBSan перевірок, 9 mock-тестів live Alerts відповіді та 22 HTTP/офлайн DOM-перевірки. Чисту ESP8266 і LittleFS збірку повторено; firmware має однаковий SHA-256, а вміст файлів пройшов readback-звірку. LittleFS hash змінюється через часову мітку створення кореневого каталогу. Timeout shim ідемпотентний.
- Додано UART-діагностику причин відмови provisioning без журналювання секретів; тимчасові C-буфери SSID, пароля Wi-Fi та адміністративного пароля обнуляються, а пароль адміністратора зберігається сервером лише після перевірки TLS-ключа. Read-only запит `GET /v.json` до наданої IP-адреси завершився TCP timeout; результат зафіксовано у `QA-device-probe.log`, модель і версію не підтверджено.
- Додано офлайн-утиліту звірки SHA-256 для двох повних резервних копій Flash та 7 синтетичних тестів. esptool 3.0 перевірено через ізольоване Python-середовище PlatformIO; апаратне зчитування не виконувалося.
- Додано прихований prompt для одного read-only live Alerts.in.ua тесту й C++ probe спільного firmware-декодера. Єдиний запит повернув HTTP 403, тож API map не декодовано й стан тривоги не встановлено; токен не записано до репозиторію, тимчасових файлів або QA-журналів. Дев’ять mock-тестів перевіряють HTTP-валідацію без мережі.
- Додано зафіксований архів 167 публічних Mozilla CA-коренів для BearSSL CertStore, provenance/ліцензійний запис і офлайн-перевірки хешу, розміру та структури архіву. Публічний `/certs.ar` входить до LittleFS payload; локальні credentials, `/local.json`, серверний сертифікат і приватний ключ не включаються.
- Закрито LittleFS staging allowlist, відхилення symlink, перевірки нормалізованих часових міток і readback усіх файлів образу; тест підтверджує, що в образі є точні публічні файли. Root creation timestamp самого LittleFS образу генерує `mklittlefs` із годинника хоста, тому повний SHA образу відрізняється між збірками.
- `LocalAdmin` обмежено спільним 5-секундним бюджетом транзакції; запит панелі пропускається, якщо опитування готового transport Alerts.in.ua настане раніше цього строку. Апаратні затримки та watchdog ще не виміряні.
- Кандидат firmware: 563,360 Б; SHA-256 `3235647a21274bfc77c3a53c9764ae1007e625c2959466533d9c8b1dc0b21c70`. Профіль збірки: 559,211/1,044,464 Б Flash-секцій, 28,915/32,768 Б IRAM, 42,916 Б суми статичних секцій (+56 Б `.noinit`). Повторні чисті збірки дали однаковий SHA-256 firmware; LittleFS hash — точний для конкретного кандидата, але змінюється разом із root timestamp.
- Фізичне обладнання, реальний TLS/UI, мережеві тайм-аути, watchdog, heap під навантаженням і відновлення не перевірено. `GD_VERIFIED_HARDWARE=0`; не схвалено для встановлення.

## Stage 7B — повторний QA (2026-11-29)
- Через `./build-candidate.sh` повторно успішно побудовано ESP8266 і LittleFS кандидати. Firmware SHA-256 збігається з двома попередніми чистими збірками; LittleFS SHA-256 для цього кандидата записано в маніфесті та `SHA256SUMS.txt`, повний образ не є байт-відтворюваним через root timestamp `mklittlefs`.
- Повторно пройшли 337 нативних, 337 UBSan, 23 Python та 22 HTTP/Chromium DOM-перевірки. Live Open-Meteo відповідь пройшла host-декодер. Alerts.in.ua GET повернув HTTP 403; відповідь не декодовано й актуальний стан тривоги не встановлено.
- Актуальні журнали: `QA-target-stage7B-2026-11-29.log`, `QA-native-stage7B-2026-11-29.log`, `QA-ubsan-stage7B-2026-11-29.log`, `QA-python-stage7B-2026-11-29.log`, `QA-web-stage7B-2026-11-29.log`, `QA-live-openmeteo-stage7B-2026-11-29.log`, `QA-alert-live-stage7B-2026-11-29.log`.
- Образи залишаються кандидатами, не схваленими для встановлення. Апаратний gate `GD_VERIFIED_HARDWARE=0`; фізичний пристрій не читали й не записували.

## Stage 7B — очищення JSON та повторні чисті збірки (2026-11-29)
- Додано гарантоване очищення тимчасового статичного JSON-документа LocalAdmin, який обробляє пароль адміністратора; тіла запиту, cookie та CSRF-буфер і надалі очищаються RAII guard-ами на кожному шляху виходу.
- Після зміни пройшли 337 нативних, 337 UBSan, 23 Python і 22 HTTP/Chromium DOM-перевірки, повторна цільова збірка та дві чисті збірки ESP8266. Обидві чисті збірки дали firmware SHA-256 `aee0592926fba8a8c6642c04dd669dd1ef8faab9e70cc7e64e8d63561575ae8a` (563,376 Б); Flash-секції 559,227/1,044,464 Б, IRAM 28,915/32,768 Б, статичні секції 42,916 Б + 56 Б `.noinit`.
- Поточні логи: `QA-native-stage7B-secret-wipe-2026-11-29.log`, `QA-ubsan-stage7B-secret-wipe-2026-11-29.log`, `QA-python-stage7B-secret-wipe-2026-11-29.log`, `QA-web-stage7B-secret-wipe-2026-11-29.log`, `QA-target-stage7B-secret-wipe-2026-11-29.log` і `QA-target-stage7B-clean-secret-wipe-{1,2}.log`. LittleFS payload пройшла readback-перевірку; повний образ змінює hash через timestamp кореня.
- Live Alerts.in.ua відповіді 403 не декодовано, актуальний стан тривоги не підтверджено. Кандидат не схвалений для встановлення; фізичний пристрій не змінювався.

## Stage 7B — UkraineAlarm API v3 та повторна цільова збірка (2026-11-29)
- За вибором користувача замінено Alerts.in.ua transport на UkraineAlarm API v3; `/local.json` використовує поле `ukraineAlarmToken`, ключ не додано до репозиторію, candidate images чи QA logs.
- Звірено офіційний SDK: provider `regionId` — рядок, `/api/v3/regions` — вкладений каталог `states`, scoped endpoint повертає список `AlertRegionModel`. Адаптер, runtime та live probe перейшли на обмежений непрозорий рядковий ID; тести покривають UUID-подібні, довгі, небезпечні та невідповідні ID. Неверифіковане зіставлення Запорізької області лишається порожнім.
- Live read-only `GET /api/v3/regions` через прихований prompt повернув HTTP 403. Тіло не декодовано, endpoint стану регіону не викликався, причина 403 і валідність ключа не встановлювались. Alert UI та Runtime лишаються Unknown і fail-closed.
- Пройшли 358 native, 358 UBSan, 28 Python і 22 HTTP/offline DOM перевірки. Після `pio run -t clean` і наступного повторного target build firmware SHA-256 збігся; повний LittleFS hash змінюється через root timestamp. Логи: `QA-target-stage7B-clean-ukrainealarm-2026-11-29.log`, `QA-target-stage7B-repeat-ukrainealarm-2026-11-29.log`. Перебудовано ESP8266-кандидат: 566,448 Б, SHA-256 `c028cdef42caf88779f8342b58bfd6e329cff4305014660f585c42dbda15646b`; Flash 562,303/1,044,464 Б, IRAM 28,915/32,768 Б, статична RAM 43,236 Б + `.noinit` 56 Б.
- `GD_VERIFIED_HARDWARE=0`; пристрій не читали й не змінювали. Бінарник і LittleFS — кандидати, не схвалені для встановлення.

## Stage 8C.4
Host client: revalidation of signed paired images and GDO1; read-only factory check, future post-Loader checks/export, real loopback HTTP install/restore rehearsal. Physical writes and activation disabled; no firmware changes.
