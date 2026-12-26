# Roadmap — стабілізація GeekDesk Ultra

**Stage 8C.53 — інтеграційний кандидат.** Далі потрібні дві свіжі повні копії Flash, приватні образи й окремі дозволи на записи. Після встановлення перевірити всі 18 полів, запас стека, тривоги, втрату Wi-Fi та добовий запуск. Причину паузи 5,1 с уточнити за новими таймінгами на платі. [План](BOARD-ACCEPTANCE-8C.53.md).

**Stage 8C.37 — перевірити запас стека на платі.** Після окремого дозволу встановити C37 і переконатися, що Soft WDT не повторюється, а `stackFreeMin` помітно більший за 48 Б. Поетапний мережевий запит потрібен лише тоді, коли паузи близько 2 с виявляться завеликими. [Звіт](../stages/STAGE-8C.37-REPORT.md).

**Stage 8C.36 — виконано на платі.** Alerts.in.ua 42/42, `drawGapMaxMs` 1961 мс, один Soft WDT. [Звіт](../stages/STAGE-8C.36-REPORT.md).

**Stage 8C.35 — перевірка TLS-дедлайну та стартової пам’яті LocalAdmin.** На C34 Alerts запит ішов **10 500 ms**, Open-Meteo відхилив heap preflight при largest block **12 568 Б**, draw gap сягнув **10 536 ms**, watchdog не спостерігався в 300-секундному знімку. C35 закриває TLS сокет при абсолютному дедлайні та не створює parsed server cert/key на startup. Публічний gate залишається 0; C35 потребує нового device soak, щоб встановити чи виправлено цикли Alerts/weather. [Звіт](../stages/STAGE-8C.35-REPORT.md).

**Stage 8C.34 — виправлення TLS дедлайну та heap LocalAdmin.** Два пасивні capture C33 не показали повторного Soft WDT, але Alerts перший раз витратив 10,4 с без тіла; після запиту `maxBlock` був 11 960 Б, тому Alerts/weather preflight відмовляв. C34 звільняє сертифікат і ключ LocalAdmin поза активною HTTPS сесією та обмежує TLS connected/read шлях загальним дедлайном. Native й UBSan: **594 перевірки кожен**; LocalAdmin lifecycle: **8/8**; gate=0 ESP8266 target build **637 344 Б**, SHA-256 `1c382be01fafb37e3527497076d8854705b22d79f1b5d38170e472d7ec9e6451`. C34 було встановлено firmware-only, але п’ятихвилинний запуск не прийняв Alerts/weather і мав draw gap до 10,5 с. Production заблокований, доки стабільний кандидат не доведе нормальні Alerts/Open-Meteo цикли, відсутність watchdog, успішний LocalAdmin save та прийнятний дисплейний ритм; TFT CS і незалежне відновлення також не перевірені. [Звіт](../stages/STAGE-8C.34-REPORT.md).

**Stage 8C.29 — завершення застарілого запиту LocalAdmin.** Приховування сторінки скасовує status request; повернення запускає свіжий. За окремими дозволами користувача приватні C29 firmware gate=1 та LittleFS встановлено й перевірено за `0x000000`/`0x300000`. UART після RESET підтвердив Alerts.in.ua active/fresh і прийняття Open-Meteo chunked JSON; виміряна максимальна пауза малювання — 5,25 с. [Звіт](../stages/STAGE-8C.29-REPORT.md).

**Stage 8C.28 — активний розділ навігації.** Відображати активний пункт згідно з URL, а не лише кліком: початковий deep link, hashchange і browser history мають однакову семантичну позначку; hash поза навігацією знімає її. Зберегти поточне foreground-оновлення статусу та апаратний gate=0. [Звіт](../stages/STAGE-8C.28-REPORT.md).

**Stage 8C.27 — живий стан LocalAdmin.** У відкритій видимій вкладці періодично оновлювати тільки локальний `/api/status`; на прихованій вкладці зупиняти таймер і негайно оновлювати стан при поверненні. Не опитувати зовнішні сервіси з браузера, зберегти 8-секундний дедлайн, ручне оновлення діагностики та тиху поведінку для screen reader. [Звіт](../stages/STAGE-8C.27-REPORT.md).

**Stage 8C.26 — bounded LocalAdmin requests.** Додати клієнтський 8-секундний дедлайн до запитів налаштувань і діагностики, включно з читанням відповіді, вимикати browser cache для API та повертати діагностичну кнопку в активний стан після тайм-ауту. Native/UBSan і target build — див. [звіт](../stages/STAGE-8C.26-REPORT.md). Gate=0; C26 не встановлювали.

**Stage 8C.25 — один HomeView розклад.** Прибрано неактивний 30-хвилинний таймер логотипа й окремий планувальник нагадування про тривогу: виробничий код і перевірки тепер спираються на єдиний `HomeViewScreenSchedule`. Native/UBSan: 557/557; тест ізольованого PlatformIO: 2/2. ESP8266 target build PASS: firmware 635 360 Б, SHA-256 `684b3c98d24757cbafaff3ff728f787293986116eb0f921a5ede59e73fe51f48`, LittleFS readback 11/11. Картки фізично не перевіряли, gate=0; мережевий `HTTPClient::GET()` лишається синхронним. [Звіт](../stages/STAGE-8C.25-REPORT.md).

**Stage 8C.24 — помітна айдентика й доступні локальні екрани.** Знак коледжу на Головній збільшено з 22 до 32 px; актуальний повноекранний рендер додано до read-only галереї LocalAdmin як автоматичну заставку. Діагностика підтримує системні світлу/темну палітри, збільшений текст, 44 px кнопку, семантичні пари назва/значення та high-contrast/forced-colors режими. Native і UBSan: 557/557; PNG і LittleFS staging тести: 3/3 кожні; ізоляція PlatformIO: 2/2; JS обох сторінок синтаксично перевірено. [Звіт](../stages/STAGE-8C.24-REPORT.md).

**Stage 8C.23 — єдина політика HTTP-відповідей.** Винесено й інтегровано перевірку HTTP 200, bounded Content-Length, close-delimited для Alerts.in.ua, chunked для Open-Meteo, `identity` encoding та `Age`. 27 нових native checks; full native/UBSan — 555/555 кожний. ESP8266 target build: 634 544 Б firmware, SHA-256 `6296f171fbbd532e38f1c82c74030e95b2dc671b637b62786aa17eea9e864b7a`, app slot 630 387/1 044 464 Б, IRAM 28 915/32 768 Б, static DRAM 45 440 Б + 56 Б `.noinit`; LittleFS readback 10/10. TLS, cadence і fail-closed semantics не змінювалися. `HTTPClient::GET()` лишається синхронним; фізичний пристрій не змінювали, gate=0. [Звіт](../stages/STAGE-8C.23-REPORT.md).

**Stage 8C.22 — стабільність часткового рендерингу.** Після зміни тільки свіжості погоди або тексту тривоги перемальовується футер, без перезапису метеоданих. Native-набір пройшов 528 перевірок, включно з перевіркою pixel writes і повного кадру. ESP8266 target build: firmware 634 128 Б, slot 629 971 / 1 044 464 Б, IRAM 28 915 / 32 768 Б, static DRAM 45 440 Б + `.noinit` 56 Б; LittleFS readback 10/10. Gate=0, на плату не записували. [Звіт](../stages/STAGE-8C.22-REPORT.md).

**Stage 8C.21 — відновлення рівної HomeView ротації після тимчасового збою Alerts опитування.** Виправлено умову, яка після `stale → current` з тією самою активною тривогою повторно відкладала заплановані картки. Native runtime перевірка: 75 перевірок пройшли; ESP8266 gate=0 build і LittleFS readback пройшли. Після встановлення C21 ще потрібне спостереження щонайменше 11 хвилин, щоби побачити перші два слоти погоди й логотипа, а також перевірити повернення на Головну. Фізичне встановлення та TFT CS, browser trust, доступність LocalAdmin, відновлення та довгий soak лишаються відкритими. [Звіт](../stages/STAGE-8C.21-REPORT.md).

**Stage 8C.20 — діагностика без оновлення файлової системи.** Сторінка `https://<ip>/diagnostics` вбудована у firmware PROGMEM; передача буферизована блоками по 192 Б, без розміщення всього HTML у статичній RAM. Gate=0 target build пройшов: 634 176 Б firmware, 630 019/1 044 464 Б app slot, 28 915/32 768 Б IRAM, 45 440 Б static DRAM + 56 Б `.noinit`; LittleFS readback 10/10. Для показу сторінки підходить firmware-only private update, але public gate=0 candidate не запускає звичайний режим і не схвалений для запису. Потрібні окремі підтвердження hardware gate та безпечної процедури відновлення; пристрій не прошивали. [Звіт](../stages/STAGE-8C.20-REPORT.md).

**Stage 8C.19 — спостережуваність швидкодії.** Gate=0 target build пройшов: 629 696 Б firmware, 625 539/1 044 464 Б app slot, 28 915/32 768 Б IRAM, 45 424 Б static DRAM + 56 Б `.noinit`; LittleFS readback 10/10. LocalAdmin показує максимальні паузи кадрів і циклів, а також останні фази мережевих запитів. Цільовий runtime-знімок ще не зроблено. Далі потрібен новий build на платі, щоби виміряти затримки та побачити, чи потрібна зміна архітектури мережі. Сам мережевий transport лишився синхронним. [Звіт](../stages/STAGE-8C.19-REPORT.md).

**Stage 8C.18 — діагностика POST LocalAdmin.** Target build PASS: 628 896 Б firmware, 624 747/1 044 464 Б app slot, 28 915/32 768 Б IRAM, 45 264 Б static DRAM + 56 Б `.noinit`; LittleFS readback 10/10. Для POST `/api/settings` додано безпечний журнал статусу, повних/часткових байтів відповіді та часу обробки/закриття; вміст запиту не виводиться. Пасивне спостереження на платі ще потрібне, щоб локалізувати незавершене відправлення або зависання під час TLS close.

**Stage 8C.17 — повноекранний знак коледжу.** Знак займає весь квадрат 240×240; текст прибрано, щоб не зменшував основну айдентику. При активній тривозі зберігається нижня капсула статусу. Target build PASS: 628 416 Б firmware, 624 267/1 044 464 Б app slot, 28 915/32 768 Б IRAM, 45 064 Б static DRAM + 56 Б `.noinit`; LittleFS 10/10. Перевірка читабельності на TFT попереду. Stage C16 мережеві таймінги зібрано, але потрібен окремий пасивний serial capture для локалізації пауз.

**Stage 8C.16 — вимірювання зовнішніх мережевих пауз.** Gate=0 target build пройшов: 628 704 Б firmware, 624 555/1 044 464 Б app slot, 28 915/32 768 Б IRAM, 45 144 Б static DRAM + 56 Б `.noinit`; LittleFS readback 10/10. У лог додано окремі `GET`, body, close і total таймінги Alerts.in.ua та Open-Meteo. Наступний крок — пасивний serial capture, щоб знайти найдовшу фазу; потім можна обрати безпечне виправлення зі збереженням частоти перевірки тривоги й fail-closed правил. Синхронний DNS/TLS/HTTP transport поки лишається блокуючим. Пристрій не прошивали.

**Stage 8C.15 — LocalAdmin/TLS responsiveness.** Gate=0 target build пройшов; прибрано зайвий повторний ACK wait після запису відповіді. Наступна перевірка valid-CSRF POST потребує пасивного спостереження плати. Окремою роботою залишається синхронний зовнішній TLS/HTTP транспорт, який блокує дисплей на кілька секунд. HomeView/ротація C14 зберігаються без змін.

**Stage 8C.14 — HomeView rotation.** Рівні 10-секундні повноекранні картки чергуються кожні 3 хв 20 с: під час тривоги — погода, логотип, тривога; без тривоги — погода та логотип. Нова/змінена підтверджена тривога має негайний пріоритет, Головна показується між картками. Малий знак коледжу завжди є на Головній. Цільова збірка пройшла; наступне — перегляд рендера та реальне спостереження переходів. Ротація не прибирає мережеві паузи: C13 виміряв до 5,304 с для Alerts і 3,296 с для погоди. Окремо відкриті valid-CSRF POST, browser trust, TFT CS, recovery і soak.

**Stage 8C.13 — HomeView-first alert cadence.** Активна тривога показується карткою на Головній; великий екран триває 10 секунд на нову/змінену підтверджену подію та повторюється раз на 10 хвилин. Gate=0 target build пройшов: 627,568 Б firmware, 623,411/1,044,464 Б app slot, 28,915/32,768 Б IRAM, 44,976 Б static DRAM + 56 Б `.noinit`; LittleFS readback 10/10. Pixel/render review і перевірка перемикань лишаються відкритими. Далі: візуальна перевірка; окремо лишаються valid-CSRF POST, browser trust, TFT CS, recovery та soak. [Звіт](../stages/STAGE-8C.13-REPORT.md).

**Stage 8C.12 — Alerts, погода, малий знак і LocalAdmin GET підтверджені; valid-CSRF POST зависає.** BearSSL-сумісну named-curve P‑256 пару записано до приватного LittleFS і перевірено readback; після RESET LocalAdmin стартує, GET `/` та `/api/settings` відповідають 200. POST без/з хибним CSRF повертає 403; валідний CSRF POST не повернув відповідь. Після no-op settings/revision лишились незмінними. Source optimization для `Unchanged` зібрана, але не встановлена й не довела усунення timeout. Публічна firmware 626,864 Б пройшла target build; gate=0. Побудову перенесено на копію PlatformIO Core у `.pio/platformio-core`; глобальні файли Core не змінювалися під час останнього build, але містять патч із попередніх запусків. Наступне: розібратися, чому valid-CSRF гілка не повертає відповідь, і підтвердити UI save на платі. Повний екран логотипа ще не спостерігався через активну тривогу. Далі: TFT CS, контрольоване відновлення Flash і довший soak. [Звіт](../stages/STAGE-8C.12-REPORT.md).

**Stage 8C.10 — історичний кандидат на діагностичне виправлення MFLN, замінений Stage 8C.12.** У 8C.12 цільова плата прийняла chunked прогноз після MFLN 4096; деталі — у [звіті 8C.10](../stages/STAGE-8C.10-REPORT.md) та [звіті 8C.12](../stages/STAGE-8C.12-REPORT.md).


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

Далі: 8B.5 Web Control Center (каталог і керування Faces) → 8B.6 Personalization (Analog/Modular після окремої реалізації та QA). Окремо — підтвердження контракту рівнів UkraineAlarm. Stage 8C Wireless Installation і Stage 9 Hardware Qualification окремо заблоковані.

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


**Актуальний етап — Stage 8A.2 Hardware Discovery, BLOCKED: USB пристрій не перелічений macOS; firmware Stage 8A.1 лишається NOT APPROVED. Див. STAGE-8A.2-HARDWARE-DISCOVERY-REPORT.md.


**Історичний етап — Stage 7C (Reliability & Safety), source candidate, НЕ схвалено для встановлення.** Нативні перевірки пройшли, але цільова компіляція заблокована через відсутність PlatformIO. Попередні показники пам’яті, хеші та звіти Stage 7B нижче є історичними, не результатами Stage 7C. Бінарники Stage 7B навмисно вилучено з нового пакета; вони залишаються в оригінальному архіві. Див. [STAGE-7C-REPORT.md](../stages/STAGE-7C-REPORT.md).

## Наступний контрольний етап

Наступна дія: фізично перепідключити data-capable USB кабель прямо до Mac і повторити enumeration. Не відкривати корпус і не натискати/замикати невідомі контакти. До появи однозначного USB-UART порту не запускати read_flash; після цього спершу підтвердити chip_id/flash_id та зробити дві незалежні повні копії. Stage 8A.3 і Stage 8B закриті до завершення Stage 8A.2.

## Історичний стан — Stage 7C

Виправлено відкладене збереження стану тривоги з обмеженням повторних спроб, класифікацію пошкодження сховища, відновлення історичної тривоги без provider mapping, залежність декодера від порядку JSON-полів і переносність тестів. 410 нативних та 410 UBSan перевірок (з включеним синтетичним scoped probe), 28 Python та 22 HTTP/offline DOM перевірки пройшли. Цільову компіляцію не виконано; поточний пакет містить тільки source candidate. Перед Stage 8 — відтворити цільову збірку через `./build-candidate.sh` і перевірити Flash/IRAM/RAM. Далі — live UkraineAlarm та апаратні ворота з історичного плану нижче.

## Історичний стан — Stage 7B

Цільову збірку ESP8266 успішно повторено після інтеграції UkraineAlarm API v3. Кандидат: 566,448 Б, SHA-256 `c028cdef42caf88779f8342b58bfd6e329cff4305014660f585c42dbda15646b`; Flash-секції 562,303/1,044,464 Б, IRAM 28,915/32,768 Б, статична RAM 43,236 Б плюс 56 Б `.noinit`, LittleFS 1,024,000 Б. 358 нативних і 358 UBSan перевірок, 28 Python-тестів та 22 HTTP/offline DOM перевірки пройшли. Повний LittleFS образ залежить від root timestamp хоста.

UkraineAlarm schema в офіційному SDK використовує рядкові `regionId` та каталог `states`; адаптер підтримує обмежені непрозорі ID. Live `GET /api/v3/regions` завершився HTTP 403. Причина відповіді та валідність ключа невідомі; статусний endpoint не викликався, регіон не зіставлений, моніторинг вимкнений і стан Unknown. Ключ не записується в workspace чи журнали.

Кандидат не схвалений для встановлення. `GD_VERIFIED_HARDWARE=0`; запит версії до заданої IP завершився TCP timeout, а TFT CS лишається невирішеним (GPIO15 проти GND). Runtime heap, браузерний TLS, затримки, watchdog, Flash ID, заводський backup та recovery не підтверджені.

## Наступні кроки

1. З’ясувати доступність UkraineAlarm API `/api/v3/regions` і отримати актуальний каталог без збереження ключа або відповіді в журналі; перевірити точний рядковий ID та тип території Запорізької області. Потім окремо підтвердити формат свіжої scoped-відповіді. До цього не вмикати опитування й не показувати відбій.
2. На конкретному пристрої read-only способом підтвердити MCU, Flash ID/обсяг, GPIO, ST7789 і розмітку; розв’язати невідповідність TFT CS.
3. Після підтвердження плати зробити дві незалежні резервні копії заводської Ultra‑V9.0.50, звірити їх офлайн і перевірити recovery на сумісній тестовій платі.
4. Провести лабораторні перевірки дисплея, LittleFS, локального HTTPS/TLS та авторизації, RAM/heap, мережевого пріоритету, watchdog, втрати зв’язку і тривалого запуску.
5. Лише після цих воріт підготувати review встановлення; фізичний запис потребує окремого погодження користувача.

До завершення перевірок `GD_VERIFIED_HARDWARE=0`; firmware.bin і LittleFS — кандидати, не схвалені для встановлення.

## Історичні статуси етапів

Нотатки нижче збережено як знімки стану на момент завершення відповідного етапу; актуальний статус наведено вище та у FIRMWARE-INTEGRATION.md.

Stage 2: незалежні ядра ClockCore, NetworkScheduler і DisplayPolicy готові до інтеграції; наступний блокер — відновити 0.1.0, підключити ESP8266 адаптери, компіляцію й вимірювання. Візуальна вимога — максимально близько до StandBy/Weather/watchOS з відкритими ресурсами.

Stage 3: нативний рендерер годинника та тривоги, відкриті маски гліфів, адаптер TFT_eSPI-кандидат. Далі — модель погоди та фактичний рендер окремого погодного екрана; паралельно необхідно відновити 0.1.0 і перевірити апаратну збірку. Не переходити до встановлення до перевірки відновлення й сумісності.

## Stage 4 — статус
Нативне ядро погоди та погодний екран готові до інтеграційного тестування. Реальний API і апаратний адаптер не перевірено. Далі: Stage 5 — документований Alerts.in.ua/UkraineAlarm adapter, перевірка семантики територій і свіжості, транспортний контракт та інтеграція з уже наявним AlertState. Перед firmware release потрібен повний PlatformIO-проєкт, компіляція, перевірені GPIO/Flash/резервна копія й фізичні тести. Не називати незалежні компоненти готовою прошивкою.

## Stage 5 — статус
Адаптер формату карти Alerts.in.ua v2, політика станів і нативні перевірки виконані. Далі Stage 6: локальний український вебінтерфейс, валідовані налаштування, авторизація, UID-каталог, редагування міста/території, яскравості, нічного режиму та діагностика без секретів. Паралельно головний блокер: вихідний 0.1.0, повна збірка PlatformIO, HTTPS-транспорт, реальні API, підтвердження UID, GPIO/Flash/recovery та фізичні тести. Не встановлювати до перевірки.

## Stage 6 — статус
SettingsCore і локальне демосередовище реалізовані; не вважати вебінтерфейс прошивки завершеним. Наступний пріоритет Stage 7 — відновити 0.1.0 або після документованого рішення інтегрувати накопичені компоненти в повний PlatformIO-проєкт; отримати toolchain, зафіксувати залежності, інтегрувати адаптери, LittleFS/credentials, TLS/NTP, HTTP/OTA, перевірити розміри, heap, GPIO та recovery. UID міста і live API мають бути перевірені до активації моніторингу. Лише після підтвердження сумісності та відновлення — окреме погодження встановлення і апаратні тести.

## Stage 7A — історичний статус
Джерельний PlatformIO-кандидат і Runtime готові до першої цільової компіляції. Наступний крок не косметична ітерація, а Stage 7B: успішна збірка ESP8266, реальні розміри і усунення SDK-помилок; потім persistence, авторизований HTTP/OTA та hardware gates. Встановлення не погоджене.

## Stage 8C.4
Host deployment client implemented; target remains 8C.3 locked. Next: validate client with MacBook private build, then first-installation candidate and explicit risk decision. No physical write or activation approved.
