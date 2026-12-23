# Stage 8C.35 — TLS дедлайн і стартова пам’ять LocalAdmin

**Статус: HOST PASS / ESP8266 BUILD PASS / DEVICE ACCEPTANCE BLOCKED / НЕ PRODUCTION.** Публічний `GD_VERIFIED_HARDWARE=0`. Усі зміни C35 зібрані й перевірені на хості. На комп’ютері не виявлено USB-UART пристрою цільової плати, тому C35 не записувався у Flash і runtime не підтверджений. LittleFS не змінювався.

## Вихідні дані C34

Після firmware-only встановлення C34 та readback перевірки було зроблено 300-секундний пасивний UART capture з DTR/RTS low. Записів у UART не надсилали.

- Alerts.in.ua завершився `httpCode=-1`, `GET=10,500 ms`, усього `10,679 ms`, 0 байт відповіді.
- Open-Meteo не пройшов memory preflight; найбільший вільний блок — `12,568` байт.
- Максимальна пауза між малюванням — `10,536 ms`.
- Soft WDT у цьому інтервалі не спостерігався. LocalAdmin залишався активним; успішний settings POST не перевірявся.

Отже C34 не виправив робочий цикл. Його точні runtime дані та обмеження наведено у [звіті C34](STAGE-8C.34-REPORT.md).

## Зміни C35

- LocalAdmin під час старту перевіряє лише наявність і дозволений розмір файлів сертифіката та ключа. BearSSL об’єкти не розбираються й не виділяються до появи локального клієнта; після сесії RAII lease звільняє їх на всіх шляхах виходу.
- BearSSL на абсолютному deadline HTTP запиту тепер закриває TLS сокет і скидає прапорець дедлайну. Це не дає HTTPClient продовжити очікування через вже буферизовані TLS байти після того, як `connected()` повідомив про завершення.
- Збережено перевірку TLS сертифіката, правила framing, memory preflight, тайм-аути та пріоритет Alerts.in.ua, fail-closed підтвердження відбою, LittleFS і `GD_VERIFIED_HARDWARE=0` у публічному профілі.

Це цільове виправлення двох спостережених причин, а не підтвердження їх усунення на пристрої.

## Перевірки та збірки

- `./run-native-tests.sh`: **594 перевірки PASS**.
- `./run-ubsan-tests.sh`: **594 перевірки PASS**.
- `python3 -m unittest -v tests.test_local_admin_secret_wiping tests.test_host_runner_headers`: **12/12 PASS** (9 LocalAdmin та 3 host-runner перевірки).
- `python3 tools/test_patch_esp8266_core.py`: **PASS**; повторне застосування патчу ідентичне для п’яти Core файлів.
- `./build-candidate.sh`: **PASS**, ESP8266 Arduino Core 3.1.2 / PlatformIO ESP8266 4.2.1 / ESP-12E, 4M1M.
- Публічний gate=0 firmware: **637,456 байт**, SHA-256 `6664fe0ea8cac27f2b1c73db0c03e096b4013b57f3b0af50e3ed61b794c5911c`.
- App slot: **633,307 / 1,044,464 байт**; IRAM **28,915 / 32,768 байт**; static DRAM **45,536 байт** плюс `.noinit` **56 байт**.
- Публічний LittleFS: **1,024,000 байт**; усі **11** allowlisted файлів пройшли readback.
- Окремо зібраний приватний gate=1 firmware для локальної апаратної перевірки: **637,456 байт**, SHA-256 `3160a77381250bbea9fc8d9c6715925915024fbd8709791b13403945c4030a64`. Файл має права `0600` у приватному каталозі поза source tree; до пакета та GitHub він не входить.
- `platformio.ini` не змінено на gate=1. TFT_eSPI попереджає, що `TOUCH_CS` не визначений (touch функції недоступні); окремо фактична розводка TFT CS лишається непідтвердженою.

## Що лишається відкритим

- C35 не встановлений: host inventory показав лише Bluetooth/debug/WLAN serial псевдопорти, без USB-UART порту цільової плати. Запису Flash не було.
- Немає C35 спостережень за Alerts, Open-Meteo, draw gap і watchdog; тому не можна сказати, що дедлайн або heap проблема вже вирішені.
- Потрібні перевірка HTTPS LocalAdmin (GET і валідний CSRF POST), повний цикл HomeView, довший soak, незалежне відновлення та фізичне підтвердження TFT CS.
- Публічний firmware лишається hardware-gated. Приватний gate=1 образ не є production релізом і не можна вважати його безпечним для встановлення лише за результатом збірки.

Host тести і компіляція не доводять апаратну стабільність чи готовність до production.
