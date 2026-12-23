# Stage 8A.W4.1 — Recovery Core & Wi-Fi Trial

2026-12-04. SOURCE NOT APPROVED. Фізичний пристрій не змінювався. Вихідний пакет базується на W3.4; звіт користувача про успішну цільову збірку W3.4 збережено в `evidence/w34-macos-build-report.json` (Loader 282928 Б, резерв 24272 Б; application 568608 Б; LittleFS 1024000 Б). Це історичні вимірювання, не розміри W4.1.

## Реалізація

- `RecoveryPolicy.h`: ізольована політика запуску, перевірка розміру Flash 4 МіБ, строгий обмежений HTTP-парсер, авторизація, двійкова рамка Wi-Fi credentials, wrap-safe тайм-аути. `GD_VERIFIED_HARDWARE=0` збережено.
- `RecoveryCore.h`: приватний режим лише для непідтвердженого апаратного кандидата, до запуску GPIO, дисплея, LittleFS, LocalAdmin, синхронізації часу та зовнішніх сервісів. AP `GeekDesk-Recovery`, адреса 192.168.4.1, не більше одного підключеного клієнта. Без автоматичного форматування або команд запису Flash. Якщо AP не вдалося запустити, повтор через 2 с. Нормальний публічний профіль із `GD_RECOVERY_PRIVATE=0` залишається hardware-gated.
- `GET /status`, `POST /wifi-trial` використовують HTTP/1.1, `Host: 192.168.4.1`, окремий `X-GeekDesk-Recovery`. Вимога точного `Content-Length` і `Content-Type: application/octet-stream` для POST. Тіло: один байт довжини SSID (1–32), один байт довжини WPA passphrase (8–63), байти SSID та ASCII passphrase; 11–97 байтів. Open Wi-Fi, 64-символьний raw PSK, cookies, Origin, chunking, неоднозначні заголовки та невідомі маршрути відхиляються. Не призначено для браузера на цьому етапі. Не надсилати реальні credentials до встановлення на дозволеному стенді.
- На час пробного STA-з'єднання HTTP-сервер зупиняється, AP вимикається. STA-тест до 20 секунд за монотонним таймером; `WL_CONNECTED` + ненульова IP дають CONNECTED; інакше TIMED_OUT або RADIO_ERROR. Після цього STA припиняється, AP і status відновлюються, клієнт має повторно підключитися до AP. Ніякий сервер навмисно не запускається у домашній мережі. Буфери заголовка, тіла і credentials очищаються через RAII. `WiFi.persistent(false)` за документацією Core 3.1.2 забороняє збереження Wi-Fi settings у Flash через відповідні API; не є доказом відсутності будь-яких внутрішніх SDK-записів або очищення всіх SDK-буферів. HTTP не TLS; конфіденційність залежить від приватної WPA2 AP і фізичного контролю пристрою. SDK transport може блокуватися довше програмних дедлайнів.
- `tools/build_wifi_recovery.py`: build-only, локально генерує два незалежні випадкові 128-бітні ключі у приватному workspace, не в ZIP. Приватні заголовок, бінарник, ELF та журнали не поширювати. Маніфест W3.4 прив'язується до нової приватної пари application/LittleFS, потім збирається Loader. Ключі вбудовано лише в приватний бінарник — вони не є паролем домашньої Wi-Fi мережі. Звичайний профіль не отримує ключів. Публічний LocalAdmin version оновлено до W4.1.
- Зміна SHA-256 LittleFS між W3.3 і W3.4 узгоджується з відомою властивістю `mklittlefs` (час кореневого каталогу); `tools/check_build.py` вже фіксує це і перевіряє точну відповідність усіх шести файлів через readback. Файли двох приватних збірок не порівнювалися незалежно.

## QA

- Recovery policy: 60/60 Native і 60/60 UBSan; fake radio adapter: 17/17 Native і 17/17 UBSan (`run-recovery-tests.sh`). Fakes перевіряють логіку, не ABI/API сумісність реального SDK, Wi-Fi, DHCP чи RF.
- Main Native/UBSan: 448/448 кожний плюс live-probe fixture; існуючі тести Loader: 133/133 Native і 133/133 UBSan. Python tests/ 49/49; Python tools/ 40/40 (включно з 6 новими recovery). Окремий тест patch_esp8266_core BLOCKED: відсутній pinned Core. Загальний discovery помилявся під час import target-dependent тесту, його не зараховано до PASS; решту запускали явним переліком модулів. Логи QA-stage W41.
- Target W4.1: BLOCKED_TOOLCHAIN. Реальні бінарники, їхні розміри, ELF RAM і фактична радіоведінка не перевірені.

## Збірка на Mac

```
source ~/.geekdesk-env/bin/activate
python3 tools/build_wifi_recovery.py
```

Очікуваний `RECOVERY_BUILD_PASS` лише якщо всі build gates проходять. Передавати лише JSON-звіт, не приватний workspace. Не запускати OTA, upload, uploadfs, write/erase, не відкривати порт для пробного запиту на реальному пристрої. Якщо блокування — повідомити статус і редагований фрагмент помилки без ключів.

## Що ще не реалізовано

Recovery Core — лише спеціальний boot-профіль і тимчасовий STA-тест, не повноцінне provisioning, не persistent Wi-Fi, не автоматичний fallback звичайної прошивки, не browser UI. Немає secure OTA, реального Flash writer, boot health/rollback. Повне відновлення після пошкодження eboot чи активного образу неможливо гарантувати без незалежного recovery. Наступне: цільова компіляція W4.1, нормальна модель boot/fallback без ослаблення hardware gate, кероване provisioning і окремий QA для OTA/recovery; фізична активація лише після підтверджених layout, backup і незалежного відновлення.

Джерело SDK: https://arduino-esp8266.readthedocs.io/en/stable/esp8266wifi/generic-class.html (persistent, Wi-Fi interface lifecycle).
