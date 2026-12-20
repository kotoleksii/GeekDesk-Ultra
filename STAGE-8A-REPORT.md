# GeekDesk Ultra — Stage 8A Network Reliability

Дата: 2026-12-02. Статус: **SOURCE CANDIDATE / NOT APPROVED**. База — Stage 7C. Зміни обмежені мережевим плануванням, контрольними точками foreground, діагностикою та тестами; TLS-патч і формат LittleFS GDS7/v1 не змінено.

Це базовий звіт Stage 8A до незалежної перевірки. Його твердження про заблоковану цільову компіляцію описують той попередній прогін. Поточна ревізія й результати наведені у [STAGE-8A.1-REPORT.md](STAGE-8A.1-REPORT.md).

## Реалізовано

- NetworkScheduler приймає alertEnabled: відсутній токен або непідтверджений mapping не створюють фіктивного запиту та не резервують вікно для тривоги. За готовності провайдера пріоритет Alert і single-flight зберігаються.
- Runtime фіксує спостережений розрив Wi-Fi до завершення активної транзакції; швидке відновлення не дозволяє прийняти стару відповідь. Закриття транспорту залишається обов’язковим. Відома тривога зберігається як історична; Clear не синтезується.
- Після спостереженого reconnect здорові сервіси отримують прискорений наступний запит, не раніше 5 с після останнього завершення; звичайний backoff невдалих запитів зберігається. Зміна території/provider ID або локації погоди скидає відповідний план старого scope; новий scope опитується при доступності мережі/часу та з урахуванням пріоритету.
- Foreground checkpoint оновлює монотонний час, обробляє NTP-подію і рендерить за 100-мс cadence під час циклу читання HTTP body та між блокувальними операціями. Після завершення Alert викликається негайний partial-render, до запису попередження у Flash. Це НЕ асинхронний DNS/TLS/HTTP, не гарантія 100-мс frame gap. Вимірювання не виконувалися на ESP8266.
- Serial діагностика без секретів: drawGapMaxMs, alertMaxMs, weatherMaxMs, adminMaxMs — максимуми від boot, плюс наявні heap/maxBlock snapshots. Alert duration включає завершальний рендер і persistence; не є чистою тривалістю HTTP. Heap snapshots не вимірюють пікове споживання всередині TLS.
- Збережено WiFi.setAutoReconnect(true), бюджети Alert 8 с / Weather 10 с / LocalAdmin 5 с, TLS verification, no redirects, no autoformat, hardware gate 0. Нових live-запитів або mapping немає.

## QA

- Native C++11: 434 перевірки (Stage 7C 410; net +24), PASS. `QA-native-stage8A-2026-12-02.log`.
- UBSan: той самий набір 434, PASS. `QA-ubsan-stage8A-2026-12-02.log`.
- Python unittest: 28, PASS. `QA-python-stage8A-2026-12-02.log`.
- HTTP/offline Chromium DOM: 22/22, PASS. `QA-web-stage8A-2026-12-02.log`. Це host demo, не BearSSL target.
- Цільова компіляція: BLOCKED — PlatformIO відсутній. Бінарники не включено. Stage 7B артефакти і логи історичні.
- Нові тести: 18 scheduler checks; runtime має 8 нових перевірок і 2 попередні перевірки об'єднано з прямим запуском Weather. Мережевий адаптер main.cpp не компілювався для ESP8266; нативний QA не є доказом його виконання.

## Codex — наступний контрольний етап (build-only)

1. Розпакувати кандидат у окремий workspace. Прочитати AGENTS.md та цей звіт. Зафіксувати SHA-256 вхідного ZIP. Не використовувати старий firmware.bin чи littlefs.bin.
2. Перевірити наявність PlatformIO і зафіксованих версій platform/espressif8266 4.2.1, TFT_eSPI 2.5.43, ArduinoJson 6.21.5. Переглянути build-candidate.sh; виконати лише build-only `./build-candidate.sh`, зберегти журнал, Flash/IRAM/DRAM, SHA-256, перевірити LittleFS allowlist і повторну збірку. Не змінювати gate. Патч BearSSL має бути ідемпотентним.
3. Запустити native, UBSan, Python та web QA; окремо перевірити main.cpp adapter, дедлайни, помилки DNS/TCP/TLS, повільні headers/body, затримку після reconnect, heap і порядок рендерингу. Симуляція/host і реальна плата — різні рівні доказів. Якщо стенд недоступний, залишити статус BLOCKED, не вигадувати вимірів.
4. До окремої апаратної кваліфікації не запускати upload/uploadfs/erase/write/OTA, не змінювати GPIO або GD_VERIFIED_HARDWARE=0. Реальне вимірювання drawGapMaxMs, watchdog і heap під час TLS вимагає дозволеного стенда та підтвердженої конфігурації.
5. Stage 8B: live UkraineAlarm тільки через прихований prompt згідно з AGENTS.md; попередній HTTP 403 залишається відкритим. Open-Meteo та NTP — окремі сценарії. Не виводити токен або ключ у журнал, не обходити TLS.

## Відкриті ризики

Синхронні DNS/HTTP GET/TLS handshake, socket reads/stop і LocalAdmin можуть блокувати foreground; на ESP8266 не підтверджено час/стек/heap/запас IRAM. Розрив, який відбувся повністю між двома tick(), може не спостерігатися; потрібна перевірка подій Wi-Fi на реальному target. Не підтверджено, чи достатній наявний поріг вільного heap 35 KB для вихідного TLS. Немає нової live-верифікації API, апаратної верифікації, factory backup/recovery або дозволу на встановлення. Пристрій є додатковим інформаційним джерелом, не заміною офіційних сповіщень.
