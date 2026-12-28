# Changelog — GeekDesk Ultra

**Stage 8C.53 — інтеграція стабільності.** Об’єднано заставку, двокрапку, зміни пам’яті адмінки, розклад карток і виправлення збереження. JSON-документ після очищення відновлюється перед повторним використанням. Повторне збереження після непевного запису звіряє стан сховища. Адмінка передає керування малюванню між завершеними TLS-операціями та поступається запланованій перевірці тривог. Нова тривога, що надійшла під час заставки, відкриває повний екран на 10 секунд одразу після неї; раніше цей час минав під заставкою. Додано вимірювання фаз і запасу пам’яті та підготовку приватного LittleFS зі збереженням сторонніх файлів. Апаратне приймання відкрите. [Звіт](docs/stages/STAGE-8C.53-REPORT.md).

**Stage 8C.52 — збереження налаштувань в адмінці.** Журнал плати: кожне збереження повертало 400, бо розбір вимагав рівно 14 полів, а сторінка шле 18 (14 обов’язкових і 4 необов’язкові перемикачі). Тепер форма перевіряється як 14 обов’язкових плюс будь-які з 4 необов’язкових і більше нічого. Документ POST (1 КБ) перенесено зі стека до об’єкта (768 байтів): із відкритою сторінкою стек падав до 240 байтів, а збереження ще й пише файл. Тести: `tests/test_admin_page_contract.py` (поля сторінки = поля прошивки), перевірка форми в `local_admin_status_payload_test.cpp`. Не перевірено на платі.

**Stage 8C.51 — рідші повноекранні екрани, знак коледжу вимкнено за замовчуванням.** Перша картка через 2 хв після запуску (було 1), далі раз на 5 хв (було 3,3) і на 8 с (було 10); повноекранна тривога при зміні стану лишається 10 с. Знак коледжу тепер вимкнено за замовчуванням, вмикається в адмінці; для цього біт 4 прапорців збереження має тепер протилежний сенс (встановлений = картка ввімкнена), тож старі записи читаються як «вимкнено». Прошивку не заливали.

**Stage 8C.50 — причина скидання в журналі.** Під час кожного запуску друкується рядок `Boot: reset reason=…`, щоб відрізнити вимкнення живлення від збою чи перезапуску сторожовим таймером. Прошивку не заливали.

**Stage 8C.49 — адмінка більше не вичерпує пам’ять і не зупиняє тривоги.** Журнал плати: відкрита сторінка адмінки знижувала вільну пам’ять до 0,7 КБ, запити тривог скасовувалися, потім збій Exception 29. Черга з’єднань LocalAdmin тепер 1 (було 5); за браку пам’яті очікуюче з’єднання закривається, а не залишається в черзі; сторінка завантажує зразки екранів лише після налаштувань, щоб не відкривати кілька з’єднань одночасно. Тести: `tests/test_local_admin_secret_wiping.py`, `web/test_demo.py`. Ще не перевірено на платі.

**Stage 8C.37 — запас стека та безпечний журнал аварій.** Менші кадри для запитів, запуску і LocalAdmin; JSON надсилається частинами. Дамп після збою друкує лише адреси коду, бо C36 вивів токен Alerts.in.ua у серійний журнал. На платі не запускали. [Звіт](STAGE-8C.37-REPORT.md).

**Stage 8C.36 — стек LocalAdmin, пам’ять TLS і коротші мережеві паузи.** Усунено переповнення стека в `/api/status`, TLS-буфери перенесено у спільну статичну область. CPU 160 МГц, скидання TCP після невдалого TLS handshake, завжди малий TLS-буфер Alerts.in.ua та журнал фаз з’єднання й heap. Native **594/594**, ESP8266 build PASS; на платі паузи близько 2 с і один Soft WDT. [Звіт](STAGE-8C.36-REPORT.md).
**Stage 8C.47.1 — пульс двокрапки без мерехтіння.** Причина: кожен крок пульсу спершу заливав колір фону на всій області двокрапки (22×63 px), а потім малював символ, тож на кадр з'являлась порожня пляма. Тепер символ малюється одним проходом без попереднього очищення (його рамка закриває всі пікселі старої двокрапки), а рівень яскравості змінюється вісьмома сходинками й перемальовується лише тоді, коли сходинка змінилась. Тест перевіряє відсутність заливки та грубі кроки.

**Stage 8C.48 — заставка запуску.** Поки плата отримує Wi‑Fi, час, перші тривоги й першу погоду, показується лише анімований знак коледжу на брендовому тлі, без написів і кроків: за 0,6 с проявляється з темряви, далі повільно «дихає» (період 2,4 с, не темніше 59%). З «Зменшити рух» стоїть без руху. Тримається від 1,5 до 25 с від увімкнення; Хвилина мовчання її одразу пропускає. Тривога заставку не скасовує (рішення власника: у Запорізькій області тривога постійна): після заставки Головна показує капсулу тривоги, а повноекранна тривога йде за звичайним розкладом. Нове `BootSplash.h`, екран `Screen::Boot`, `CollegeLogoRenderer::boot`, `motion::bootLevel`. Прошивку не заливали.

**Stage 8C.47 — знак коледжу не накладається на час у Модульному вигляді.** Знак 28 px у куті картки годинника перекривав першу цифру; тепер 20 px у куті (`faceMarkX/Y/Side`) і тест перевіряє, що він не торкається цифр найширшого часу.

**Stage 8C.46 — картки в ротації та Хвилина мовчання у вебі.** Нова секція «Картки» на сторінці налаштувань: Погода, Назва коледжу й Хвилина мовчання (09:00) вмикаються окремо. Картка тривоги не вимикається ніколи: якщо вимкнені всі необов'язкові картки, Головна лишається на екрані, а тривога з'являється в ротації й одразу при зміні стану. Поля `weatherCard`, `collegeCard`, `minuteOfSilence` необов'язкові в POST (відсутнє поле зберігає поточне значення). Зберігання: біти 3–5 байта прапорців запису GDS7, інвертовані, тож старий запис і нові налаштування за замовчуванням байт-у-байт сумісні; запис із вимкненою карткою старіша прошивка не прочитає (відкат скине налаштування).

**Stage 8C.45 — потоковий розбір КАБ (ще не підключений).** `ActiveAlertsScan.h` читає `/v1/alerts/active.json` (≈32 КБ по всій країні) шматками, тримає в пам'яті одну тривогу (≤1,5 КБ) і відповідає лише на одне запитання: чи несе активна тривога обраної області загрозу `guided_aerial_bombs`. Не змінює рівень і не впливає на відбій; обірване, незбалансоване чи завелике тіло дає `Malformed`, а не результат. Тест перевіряє однаковий результат для будь-якого розміру шматків. До мережі не підключено: назву поля підтверджено лише документацією, живої відповіді з КАБ ще не було.

**Stage 8C.44 — стримана анімація та «Зменшити рух».** Нове `Motion.h`: пульс золотої двокрапки на Головній (період 2 с, не темніше 43%), ледь помітний пульс смуги активної тривоги (Головна й повний екран, не темніше 67%) і плавне вмикання підсвітки за 200 мс після зміни екрана. Перемальовуються лише двокрапка та смуга; текст, піктограма й дія не рухаються. Тривога й відбій з'являються одразу: пульс не затримує перемальовування, а екран тривоги й будь-яка активна тривога вмикають підсвітку без розгону. Анімація йде лише в тих самих контрольних точках, що й малювання (не з TLS-колбека). Налаштування `reduceMotion` (веб-перемикач «Рух → Зменшити рух») вимикає все; зберігається бітом 2 байта прапорців запису GDS7 (за замовчуванням 0, запис не змінюється, доки перемикач вимкнений); POST без поля зберігає поточне значення. Старішу прошивку після ввімкнення перемикача такий запис не прочитає: відкат на старий образ скине налаштування.

**Stage 8C.43 — Головна з підписами 17 px.** Статус тривоги на Головній тепер шрифтом Body 17 px: «Тривога / повітряна», «Тривоги / немає», «Загроза / попередня», «Тривога / часткова». Червоний текст на синьому фоні світліший (`criticalOnNavy`, ≥4,5:1, перевіряє тест); раніше був 4,4:1. Тест ширини перевіряє кожен статус шрифтом Body.

**Stage 8C.42 — повноекранна тривога в новій мові.** Екран тривоги перероблено за схваленим макетом: 4-піксельна смуга кольору рівня, шапка з маркою, територією та часом, піктограма 48 px, назва рівня шрифтом 26 px у двох рядках, причина шрифтом 17 px і одна дія білим («Перейдіть в укриття» або «Перевірте сповіщення»). Нові шрифти Body 17 px і Title 26 px лежать в окремому `DisplayGlyphsAlert.h` (`tools/generate_alert_glyphs.py`), старі маски не змінені; прошивка +17 КБ. Підписи частково виправлені: «Окремі райони» замість довгого рядка, що не вміщався. Тест перевіряє, що кожен варіант тексту вміщується в колонку й має гліфи. Логіка рівнів і правило відбою не змінені. Рівень «Загроза КАБ» не додано: у карті Alerts.in.ua (R/Y/P/N/A) його немає, КАБ є лише типом загрози в `/v1/alerts/active.json` (відповідь по всій країні ≈32 КБ), тож потрібен окремий потоковий розбір.

**Stage 8C.41 — виправлення за UX-оглядом.** Статус тривоги на Погоді «Стан невідомий» більше не обрізається (раніше «Стан тривоги невідо…»); мітка «Погода неактуальна» стоїть над температурою й пояснює, що саме застаріло; іконка й температура в погодинних колонках центруються парою; температура на Головній без «+», як на Погоді. Веб: поля нічного часу завжди у 24-годинному форматі (текст `ГГ:ХХ` із перевіркою) замість типу `time`, що залежав від мови браузера. Екран назви коледжу центровано по вертикалі (знак і назва зміщені на 12 px вниз; по горизонталі було 0,5 px), перевірка центрування в тесті. Нові перевірки ширини для статусів Погоди й колонок. Логіка тривог не змінена.

**Stage 8C.40 — бренд веб-сторінки налаштувань.** `web/index.html` отримала плоский брендовий вигляд: навігація College 1.1 із золотим акцентом і векторним знаком, секції без карток із тонкими лініями, кнопки й перемикачі в кольорах бренду, світла й темна схеми, підвищений контраст і forced-colors. Нових налаштувань, полів API і правил доступу немає; CSRF, підмережа, Origin і 8-секундні ліміти не змінені. Перемикачі мають контраст ≥3:1, текст ≥4,8:1. Знімки `design/control-*.png` оновлені; демо-сервер віддає картку з назвою коледжу.

**Stage 8C.39 — плоский брендовий вигляд.** Головна, Погода й екран назви перероблені за схваленими макетами: без карток і скла, тонкі розділювачі, ліва вісь заголовка, золота двокрапка в часі (College 1.2). Знак тепер береться з офіційного вектора `assets/college-logo-mark.svg` (`tools/generate_college_logo_mask.py`, парність перевіряє `--check`). Тривога на Головній отримала червону смугу над колонкою статусу; логіка тривог, правило відбою та розклад не змінені. Екран логотипа показує знак і назву «Запорізький електротехнічний фаховий коледж». Фон Погоди — навігаційний градієнт бренду (без залежності від стану неба), оновлення лише статусу перемальовує тільки шапку (до 88 рядків). Шрифт Inter; Amatic SC не використовується.

**Stage 8C.37 — виправлення тексту й піктограм екранів.** Додано символ «·» до шрифту (раніше малювався як «?»). Статус тривоги на Головній більше не обрізається: «Тривога уточнюємо» замінило «не оновлена», ширина тексту 88 px. Екран погоди: рядки розсунуто, нижній напис більше не обрізається краєм панелі. Піктограми масштабуються за площею пікселя, а не найближчим сусідом; маски зберігаються 40×40. Нові перевірки: кожен напис має гліфи, кожен статус вміщується, рядки погоди не перекриваються. Мережевий код не змінювався; на плату не встановлювали, gate=0. [Звіт](docs/stages/STAGE-8C.37-REPORT.md).
**Stage 8C.38 — Головна першою після запуску.** Збережена після вимкнення тривога більше не відкриває повний екран на старті: Головна показує статус тривоги, перша свіжа відповідь із тим самим станом не перериває її (раніше повний екран міг тривати до 20 с). Нова або змінена підтверджена тривога, зміна відомого рівня та планові картки працюють як раніше; відбій без свіжого підтвердження не показується. [Звіт](docs/stages/STAGE-8C.38-REPORT.md).

**Stage 8C.37 — запас стека та безпечний журнал аварій.** Менші кадри для запитів, запуску і LocalAdmin; JSON надсилається частинами. Дамп після збою друкує лише адреси коду, бо C36 вивів токен Alerts.in.ua у серійний журнал. На платі не запускали. [Звіт](docs/stages/STAGE-8C.37-REPORT.md).

**Stage 8C.36 — стек LocalAdmin, пам’ять TLS і коротші мережеві паузи.** Усунено переповнення стека в `/api/status`, TLS-буфери перенесено у спільну статичну область. CPU 160 МГц, скидання TCP після невдалого TLS handshake, завжди малий TLS-буфер Alerts.in.ua та журнал фаз з’єднання й heap. Native **594/594**, ESP8266 build PASS; на платі паузи близько 2 с і один Soft WDT. [Звіт](docs/stages/STAGE-8C.36-REPORT.md).

**Stage 8C.35 — дедлайн TLS і heap LocalAdmin.** При завершенні абсолютного TLS deadline BearSSL закриває сокет, щоб HTTPClient не продовжував приймати буферизовані байти. LocalAdmin перевіряє наявність і розмір PEM файлів на старті, а розбирає їх лише для реального LAN клієнта. Межі пам’яті, TLS перевірка, framing і fail-closed поведінка не послаблювалися. Це кандидат; C34 runtime ще не був стабільний і production не підтверджено. [Звіт](docs/stages/STAGE-8C.35-REPORT.md).

**Stage 8C.34 — виправлення мережевих зависань і heap LocalAdmin.** BearSSL `connected()` завершує запит, коли минув абсолютний дедлайн, тож HTTP idle-read timeout не продовжує транзакцію. LocalAdmin перевіряє TLS-файли при старті, звільняє ключі поки немає клієнта та тримає їх лише під час адміністративної сесії. Пороги пам’яті, TLS перевірка, framing, пріоритет тривог і LittleFS не послаблено. Native/UBSan **594/594**, окремі LocalAdmin lifecycle checks **8/8**, ESP8266 gate=0 build **637 344 Б**. C34 встановлено без запису LittleFS, але п’ятихвилинне спостереження не прийняло Alerts/weather; максимальна пауза малювання була 10,5 с. [Звіт](docs/stages/STAGE-8C.34-REPORT.md).

**Stage 8C.33 — HomeView та Хвилина мовчання.** Дата вирівняна зі знаком коледжу; підтверджений відбій зелений на Home, Weather, Analog та Modular. Щодня о 09:00 за київським місцевим часом показується тиха статична заставка; повноекранний сигнал нової/зміненої тривоги перериває її, поточний тривожний стан має нижню плашку. Буфер прогнозу збільшено, щоб крайні рядки температури не обрізалися до рендерера. Native/UBSan **594/594**, цільова збірка **636,880 Б**. Кандидат не встановлювали. [Звіт](docs/stages/STAGE-8C.33-REPORT.md).

**Stage 8C.29 — завершення застарілого запиту LocalAdmin.** Приховування вкладки скасовує попередній `/api/status`, а пізня відповідь не перезаписує актуальний стан. Статусний firmware label оновлено до C29. За окремими явними дозволами користувача приватні C29 gate=1 firmware і LittleFS записані точково та перевірені digest readback; public gate=0 незмінний. UART після запуску підтвердив обидва провайдери. [Звіт](docs/stages/STAGE-8C.29-REPORT.md).

**Stage 8C.28 — доступна навігація.** Виділений розділ LocalAdmin тепер відповідає hash-адресі та синхронізується при прямому переході й історії браузера. Візуальне виділення використовує той самий `aria-current="location"`, що й екранний читач. [Звіт](docs/stages/STAGE-8C.28-REPORT.md).

**Stage 8C.27 — живий стан LocalAdmin.** Додано періодичне оновлення стану раз на хвилину у видимій вкладці та негайне оновлення після повернення у фокус. У фоні запити зупиняються, а автоматичні оновлення не засмічують оголошення screen reader. Зовнішні Alerts.in.ua/Open-Meteo запити та частота їхнього опитування не змінювалися. [Звіт](docs/stages/STAGE-8C.27-REPORT.md).

**Stage 8C.26 — bounded LocalAdmin requests.** Додано спільний 8-секундний дедлайн для запитів LocalAdmin та окреме повідомлення про завислий пристрій; timer охоплює повне читання JSON, а діагностика завжди відновлює кнопку після помилки. HTTPS, CSRF, upstream-мережеві запити та HomeView cadence не змінювалися. [Звіт](docs/stages/STAGE-8C.26-REPORT.md).

**Stage 8C.25 — один HomeView розклад.** Прибрано невикористаний 30-хвилинний таймер логотипа й окремий планувальник нагадування про тривогу. Тести тепер перевіряють тільки фактичний рівний 200-секундний цикл із Головною між десятисекундними картками погоди, логотипа й повноекранної тривоги. Native/UBSan: 557/557; ESP8266 target build і LittleFS readback 11/11 пройшли. Gate=0; C25 не встановлено. [Звіт](docs/stages/STAGE-8C.25-REPORT.md).

**Stage 8C.24 — помітна айдентика й доступні локальні екрани.** Знак коледжу на Головній збільшено з 22 до 32 px; актуальний повноекранний рендер додано до read-only галереї LocalAdmin як автоматичну заставку. Діагностика підтримує системні світлу/темну палітри, збільшений текст, 44 px кнопку, семантичні пари назва/значення та high-contrast/forced-colors режими. Native і UBSan: 557/557; PNG і LittleFS staging тести: 3/3 кожні; ізоляція PlatformIO: 2/2; JS обох сторінок синтаксично перевірено. ESP8266 target build PASS: firmware 635 360 Б, app slot 631 211/1 044 464 Б, IRAM 28 915/32 768 Б, static DRAM 45 456 Б; LittleFS readback 11/11. Gate=0; C24 не встановлено; `HTTPClient::GET()` лишається синхронним. [Звіт](docs/stages/STAGE-8C.24-REPORT.md).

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

**Stage 8C.12 — Alerts.in.ua і погода перевірені на цільовій платі; повна кваліфікація відкрита.** Alerts HTTP 200/TLS=1 прийняв UID 12 як Active/Red. Open-Meteo HTTP 200 використав chunked transfer encoding; MFLN 4096 узгоджено, 996-Б тіло декодовано й прийняте кешем. Публічний source gate лишився 0. [Звіт](docs/stages/STAGE-8C.12-REPORT.md), serial follow-up (локальний файл, не публікується).

**Stage 8C.11 — configurable UkraineAlarm scope (SOURCE CANDIDATE ONLY).** `/local.json` може задавати точний рядковий `ukraineAlarmRegionId`; відповідь має підтвердити region name і `State`, інакше вона лишається Unknown. Відсутній або некоректний ID / token вимикає лише alert polling, не Wi-Fi чи погоду. Weather зберігає Stage 8C.10 MFLN handshake fix. Host QA PASS; live API та target build залишаються відкритими. [Звіт](docs/stages/STAGE-8C.11-REPORT.md).

**Stage 8C.10 — історичний Open-Meteo MFLN handshake fix, замінений Stage 8C.12.** Погодний HTTP запит перейшов на HTTP/1.1 keep-alive, щоб перевірити `getMFLNStatus()` до від’єднання TLS клієнта. Пізніше live Open-Meteo відповів chunked; Stage 8C.12 прийняв обмежене тіло, декодував прогноз і перевірив його на ESP8266. [Звіт 8C.10](docs/stages/STAGE-8C.10-REPORT.md), [поточний звіт](docs/stages/STAGE-8C.12-REPORT.md).


**Stage 8C.5 — SOURCE NOT APPROVED.** Приватний first-install Loader та Unified Recovery із підписаним firmware-only OTA; публічні профілі лишаються заблокованими. Нова локальна компіляція: `python3 tools/first_install.py build --factory-zip PATH`. Фізичні дії лише окремо після перевірки build і прийняття ризику Wi-Fi-only. [Звіт](docs/stages/STAGE-8C.5-REPORT.md). Попередні записи нижче історичні.


**Stage 8C.3 — поточний SOURCE NOT APPROVED (partial).** Блокова сесія інсталяції та повернення до pinned factory image, повторний readback, RTC copy adapter; усі шість маршрутів запису заблоковано незмінним gate=0. Host rehearsal лише офлайн; actual sender/browser installer не завершено. Build-only `python3 tools/build_wifi_only.py --factory-zip PATH`. [Звіт](docs/stages/STAGE-8C.3-REPORT.md).

**Stage 8C.2 — поточний SOURCE NOT APPROVED (partial).** DIO / 4 MiB / 40 MHz, pinned offline factory ZIP, оцінка переходу 4M3M→4M1M, авторизований read-only post-Loader export кандидатної старої FS. Build-only `python3 tools/build_wireless_deployment.py --factory-zip PATH`. Target BLOCKED_TOOLCHAIN; physical write/activation та network write routes DISABLED. Повна передміграційна копія й незалежне відновлення відсутні. [Звіт](docs/stages/STAGE-8C.2-REPORT.md).

**Stage 8B.7 — історичний SOURCE NOT APPROVED.** Product Design Review: аудит Faces, попереджень і вебпанелі; уточнений ритм Weather, композиція прогнозу, незалежне перемальовування модулів, mobile DOM/visual order і доступність довгого preview. Native/UBSan 563/563, Python 49+84, HTTP/DOM 58/58; 35 кадрів незмінні й 11 оновлені. Target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_product_review.py` з наявною Release Authority. [Звіт](docs/stages/STAGE-8B.7-REPORT.md), [галерея](design/preview.html). Фізичне встановлення заблоковано.

**Stage 8B.6 — історичний SOURCE NOT APPROVED.** Personalization: чотири Faces, основний та нічний вибір, ротація 2/4, GDS7/v2 із читанням v1, спільний Web Control Center. Native/UBSan 543, Python 49+84, HTTP/DOM 54/54, 36 незмінних + 10 нових кадрів. Target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_personalization.py`. [Звіт](docs/stages/STAGE-8B.6-REPORT.md), [галерея](design/preview.html). Фізичне встановлення заблоковано.


**Stage 8B.5 — історичний SOURCE NOT APPROVED.** Web Control Center: адаптивна macOS-inspired навігація, каталог прев’ю Digital/Weather, ніч/тривоги, незалежний знімок стану, контроль незбережених змін, збереження чернетки при конфлікті. Native/UBSan PASS, Python 49+84, HTTP/DOM 44/44. Target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_control_center.py` із наявною Release Authority. [Звіт](docs/stages/STAGE-8B.5-REPORT.md), [галерея](design/preview.html). 8B.6 — Personalization (Analog/Modular і реальний вибір Face). Фізичний запис заблоковано.

**Stage 8B.4.1 — історичний SOURCE NOT APPROVED.** HomeView-inspired GeekDesk Faces: Digital/Weather, спільний renderer 10 погодних символів, температура Light 70 px, оригінальне поле атмосфери 3 721 Б і композиція прогнозу зі змішаним фоном. Native/UBSan PASS (43 display, 59 weather), Python 49+84, Web 30/30; 36 нативних PNG, 11 попереджувальних кадрів + weather-alert незмінні. Target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_homeview_design.py` із наявною Release Authority. [Галерея](design/preview.html), [звіт](docs/stages/STAGE-8B.4.1-REPORT.md). Analog/Modular — наступні, не реалізовані. Фізичний запис заблоковано.

**Stage 8B.4 — історичний SOURCE NOT APPROVED.** Weather Experience: атмосферні RGB565 градієнти, 10 оригінальних згладжених символів, спільні токени, незалежний нижній блок статусів. Native/UBSan PASS (43 display, 54 weather), Python 49+84, Web 30/30. Target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_weather_experience.py` з наявною Release Authority. [Галерея](design/preview.html), [звіт](docs/stages/STAGE-8B.4-REPORT.md).

**Stage 8B.3 — історичний SOURCE NOT APPROVED.** Clock Experience: Inter Display SemiBold 78 px, центровані стабільні комірки, Inter Medium 26 px, окремі зони статусів, частковий рендеринг. Native/UBSan PASS (43 display, 49 weather), Python 49+84, Web 30/30. Target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_clock_experience.py` з наявною Release Authority. [Галерея](design/preview.html), [звіт](docs/stages/STAGE-8B.3-REPORT.md).

**Stage 8B.2 — історичний SOURCE NOT APPROVED.** Окремий `ThreatLevel`, незалежний від scope; реальний UkraineAlarm v3 contract рівнів не підтверджено, runtime класифікація заблокована. Жовтий/червоний/невідомий — окремі нативні кадри, власні згладжені символи, системна iOS/macOS ієрархія, час у footer, дія в пріоритеті. Host Native/UBSan PASS, Python 49+84, Web 30/30; target BLOCKED_TOOLCHAIN. Build-only `python3 tools/build_alert_design.py` з наявною Release Authority; без Flash write/OTA. [Галерея](design/preview.html), [звіт](docs/stages/STAGE-8B.2-REPORT.md).

**Stage 8B.1 — історичний SOURCE NOT APPROVED.** Автономний аудит дисплея: спільні RGB565 токени, компонування температури за метриками, центрований короткий прогноз, контраст статусу й тривоги, 23 нативні кадри та узгоджене вебпрев’ю. Native/UBSan PASS (31 display, 49 weather у кожному); Python 49+84, Web 22/22. Target BLOCKED_TOOLCHAIN. `python3 tools/build_display_audit.py` — build-only, наявна Release Authority, очікуваний `QUALIFICATION_BUILD_PASS`. [Галерея](design/preview.html), [звіт](docs/stages/STAGE-8B.1-REPORT.md). Stage 8B дозволено лише offline; фізичний запис і апаратний запуск залишаються заблокованими.

**Stage 8A.W5.4 — історичний SOURCE NOT APPROVED (Mac build QUALIFICATION_BUILD_PASS, rev 4).** Уніфіковано кандидатні режими DOUT / 4 MiB / 40 MHz; додано строгий offline parser двох E9-образів Arduino Core 3.1.2, CRC, XOR, padding, меж сегментів та порівняння eboot секторів усіх трьох бінарників. `python3 tools/build_wifi_qualification.py` — build-only із наявною Release Authority. `QUALIFICATION_BUILD_PASS` означає лише валідність кандидатних файлів. Host 8 нових Python тестів, tools 84/84, main 49/49, Native/UBSan main, Loader і Recovery PASS; target BLOCKED_TOOLCHAIN. W5.3 Mac build PASS із header mismatch — історичний. Фізичний запис, HTTP writer та eboot activation заблоковано. Див. [звіт W5.4](docs/stages/STAGE-8A.W5.4-REPORT.md).

**Stage 8A.W5.3 — історичний SOURCE NOT APPROVED (Mac build PASS; header mismatch).** Installer Core: секторний staging обох pin-образів, readback SHA-256, FF-padding, копіювання LittleFS та підготовка лише пропозиції commit. ESP8266 SDK adapter compile-only, write gate 0, HTTP write routes/RTC activation відсутні. Build-only `python3 tools/build_wifi_installation.py` використовує наявну Release Authority, додає `wireless_installer` з порівнянням заголовків та кандидатною розміткою. Host 170/170 Native і UBSan, Python tools 76/76, main 49/49; target BLOCKED_TOOLCHAIN. W5.2 Mac build PASS — історичний. Див. [звіт W5.3](docs/stages/STAGE-8A.W5.3-REPORT.md).

**Stage 8A.W5.2 — історичний SOURCE NOT APPROVED (Mac build PASS).** Постійна локальна RSA-2048 release authority, явна одноразова ініціалізація, стабільний публічний ключ, ексклюзивне блокування збірки та монотонне резервування ревізій до компіляції. Підпис GDO1 role 2 і paired manifest одним ключем; firmware вбудовує власну ревізію як мінімум, рівні й старі образи відхиляються. OTA залишається dry-run, hardware gate 0. Target BLOCKED_TOOLCHAIN; W5.1 Mac build PASS — історичний. Перша збірка `python3 tools/build_wifi_release.py --init-authority`, наступні без прапорця. Див. [звіт W5.2](docs/stages/STAGE-8A.W5.2-REPORT.md). Нижче історичні записи.


**Stage 8A.W5.1 — історичний SOURCE NOT APPROVED (Mac build PASS).** Приватний Unified-профіль поєднує штатний код та Recovery. Спільний RTC Boot Health; вибір режиму до GPIO; за дозволеної апаратури — preflight конфігурації та 20 с на STA/IP, fallback до Recovery до запуску дисплея та HTTPS. Hardware gate 0, поточний Unified-кандидат може лише Recovery (за сумісного Flash); OTA GDO1 role 2 — dry-run. Loader pin-ить Unified, а public normal build лишається контрольним. Host QA: Unified 84/84, Recovery/Boot Health 221/221, OTA 972/972 для кожної ролі (всі у Native й UBSan); Python 49+54. Target BLOCKED_TOOLCHAIN. W4.4 Mac build PASS — історичний. Команда `python3 tools/build_wifi_unified.py`, очікуваний `UNIFIED_BUILD_PASS`. Див. [звіт W5.1](docs/stages/STAGE-8A.W5.1-REPORT.md). Нижче історичні записи.


**Stage 8A.W4.4 — історичний SOURCE NOT APPROVED (Mac build PASS).** GDO1: RSA-2048/SHA-256 перевірка підписаного маніфесту та потокове приймання Recovery-образу через приватний AP, без запису. Тестова authority генерується локально; фіксований floor ревізії не є durable anti-rollback. Host Native/UBSan 969/969 кожен; target BLOCKED_TOOLCHAIN, Core patch BLOCKED. W4.3 Mac build PASS за звітом користувача, історичний. Команда `python3 tools/build_wifi_ota.py`, очікуваний `OTA_VERIFY_BUILD_PASS`. Див. [звіт W4.4](docs/stages/STAGE-8A.W4.4-REPORT.md). Нижче історичні записи.

**Stage 8A.W4.3 — поточний SOURCE NOT APPROVED.** Двослотовий журнал Wi-Fi GDW1, CRC-32, ревізія/CAS, перевірка readback, одноразова пропозиція після STA trial (60 с для підтвердження); запис перевірено тільки з mock backend. Target LittleFS adapter read-only, штатний профіль читає журнал після hardware gate, legacy `/local.json` для Wi-Fi лише за порожнього журналу. Recovery залишається RAM-only. Два окремі target build profiles: `normal_application` (public hardware-gated) та `application` (recovery-only, саме його pin-ить Loader). W4.2 Mac build PASS — історичний (Recovery 370256 Б, Loader 282928 Б); W4.3 target BLOCKED_TOOLCHAIN. `python3 tools/build_wifi_recovery.py`, очікуваний `PROVISIONING_BUILD_PASS`. Flash write/OTA/installation BLOCKED. Див. [звіт W4.3](docs/stages/STAGE-8A.W4.3-REPORT.md). Нижче — історичні записи.

**Stage 8A.W4.2 — історичний SOURCE NOT APPROVED (Mac build PASS за наступним звітом користувача).** Приватний Recovery Boot Health з RTC RAM, 30 с спостереження AP, 3 непідтверджені завантаження → Safe Mode (лише status). Нормальний профіль hardware-gated. W4.1 Mac build PASS (application 573664 Б, Loader 282928 Б) — історичні дані; W4.2 target BLOCKED_TOOLCHAIN. Компіляція: `python3 tools/build_wifi_recovery.py`, очікуваний `BOOT_HEALTH_BUILD_PASS`. Запис Flash/OTA заблоковано. Див. [звіт W4.2](docs/stages/STAGE-8A.W4.2-REPORT.md). Нижче — історичні записи.

**Stage 8A.W4.1 — історичний SOURCE NOT APPROVED.** Приватний Recovery Core до GPIO/LittleFS, AP та авторизований RAM-only Wi-Fi trial; нормальний профіль hardware-gated. W3.4 Mac build PASS (Loader 282928 Б). W4.1 target BLOCKED_TOOLCHAIN; запис Flash/OTA не реалізовано. Команда: `python3 tools/build_wifi_recovery.py`. Див. [звіт W4.1](docs/stages/STAGE-8A.W4.1-REPORT.md). Нижче історичні записи.


**Stage 8A.W3.4 — історичний SOURCE NOT APPROVED.** Парний manifest v2, LittleFS dry-run admission, candidate staging layout, host-only sector-copy simulation. W3.3 Mac build PASS (282448 Б Loader); W3.4 target BLOCKED_TOOLCHAIN. Flash write, activation та реальне wireless deployment заблоковані. Main W1 незмінний, hardware gate 0. Див. [звіт W3.4](docs/stages/STAGE-8A.W3.4-REPORT.md). Нижче історичні записи.


**Stage 8A.W3.3 — актуальний source candidate, NOT APPROVED.** RAM-only image admission; локальний RSA-підпис маніфесту та pin SHA-256, без запису Flash. Main W1 незмінний. 77 нових Native/UBSan checks кожний, 13 нових Python tests. Цільова компіляція W3.3 BLOCKED_TOOLCHAIN; потрібна збірка на Mac через `python3 tools/build_wifi_admission.py`. Див. [звіт](docs/stages/STAGE-8A.W3.3-REPORT.md). Нижче — історичні записи.


**Stage 8A.W3.2 — історичний source candidate, NOT APPROVED.** Build-only wrapper підготовлено, 12 нових host-тестів пройдено; target build BLOCKED_TOOLCHAIN. Main W1 та Loader W3.1 runtime незмінні. Див. [звіт](docs/stages/STAGE-8A.W3.2-REPORT.md). Нижче — історичні записи.


**Stage 8A.W3.1: окремий діагностичний ESP8266 Loader у `migration-loader/`, приватний AP і read-only status; запис/OTA не реалізовано. SOURCE NOT APPROVED; main W1 / hardware gate 0. Див. [звіт](docs/stages/STAGE-8A.W3.1-REPORT.md).**


## Stage 8A.W3 — Migration preflight (2026-12-04)
- Factory identity confirmed from user-provided /v.json.
- Offline identity and bounded binary inventory; 10 new tests, 49 Python tests pass.
- Firmware unchanged; installation blocked.

## Stage 8A.W1 — Wi-Fi-first (2026-12-04)
- Read-only Wi-Fi telemetry in authenticated status API; OTA explicitly unsupported.
- Linux default system-header fix; native/UBSan 449 each, Python 39; target build blocked.
- Source only, hardware gate 0, no writes to physical device. See STAGE-8A.W1-REPORT.md.

## Stage 8A.2 — Hardware Discovery (2026-12-02)
- macOS USB inventory не показав зовнішнього пристрою чи USB-UART serial port; апаратна ідентифікація та factory backup заблоковані.
- esptool.py v3.0 та backup verifier перевірені локально; 7 verifier unit tests пройшли. Жодної команди до пристрою не надсилали.
- Не змінювали прошивку, GPIO або Flash; GD_VERIFIED_HARDWARE=0. Stage 8A.3/8B не починали.

## Stage 8A.1 — Target Verification Candidate (2026-12-02)
- Незалежно перевірено Stage 8A source candidate, PlatformIO-конфігурацію та мережеву/безпекову поведінку.
- Виправлено сумісність Core timeout patch із чистим Arduino Core 3.1.2 та додано ідемпотентний регресійний тест.
- Очищаються додаткові тимчасові копії чутливих даних LocalAdmin та HTTPClient Authorization; збережено redaction заголовка у debug-логу.
- Виправлено класифікацію зовнішніх json-c заголовків у host C++11/UBSan scripts, щоби сторонні попередження не ламали -Werror.
- Пройшли 434 native, 434 UBSan, 39 Python, 22 HTTP/Chromium DOM перевірки та дві чисті ESP8266 build-only компіляції.
- Новий firmware/LittleFS — candidate NOT APPROVED. Апаратна кваліфікація, фактичні TLS/heap/watchdog виміри та перевірка GPIO залишаються відкритими.

## Stage 8A — Network Reliability (2026-12-02)

- Eligibility-aware scheduler, latched disconnect, reconnect refresh with cooldown, scope reset, foreground checkpoints and timing diagnostics. Native/UBSan 434 checks each; Python 28. Target build blocked. See STAGE-8A-REPORT.md.

## Stage 7C — Reliability & Safety (2026-12-02)

- `WarningPersistence`: запис після обробки відповіді та в runtime loop, без прив’язки до рендерингу; об’єднання змін, повтори 5–60 с, контроль результату, скасування застарілих намірів, повторне узгодження непідтвердженого запису.
- `LittleFsStateStore`: явні Empty/Healthy/Recovered/Corrupt, блокування provisioning та записів за відсутності валідних слотів при наявності пошкоджених файлів; перевірка парності слота і всього повторно прочитаного payload. Формат GDS7/v1 не змінено.
- `Runtime`/`AlertService`: історична тривога для локально обраної території відновлюється без підтвердженого зовнішнього ID; моніторинг не активується, стан лишається Unknown.
- `UkraineAlarmDecoder`: перевірка точного типу регіону після розбору всіх полів; JSON key order не змінює результат.
- C++ тестові скрипти: `-I` замість `-isystem` для json-c; нові регресійні сценарії. 410 native + 410 UBSan, 28 Python, 22 HTTP/offline DOM.
- Оновлено label Stage 7C та генератор майбутнього маніфесту. Цільова компіляція заблокована; новий пакет без firmware.bin/littlefs.bin. Hardware gate лишається 0.

## Stage 1 — 2026-11-28
- Додано незалежну політику стану тривоги та нативні тести.
- Описано контракт інтеграції, відновлення і межі перевірки.
- Вихідний проєкт 0.1.0 не змінено: архів недоступний.

## Stage 2 — 2026-11-28
- Додано ClockCore, NetworkScheduler, DisplayPolicy, 43 нові нативні перевірки.
- Збережено AlertState та 27 попередніх перевірок без змін.
- Додано статичний 240×240 візуальний прототип StandBy/Weather/Night/Alert та дизайн-специфікацію.
- Оригінальний 0.1.0 не знайдено; це не збірка прошивки.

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
