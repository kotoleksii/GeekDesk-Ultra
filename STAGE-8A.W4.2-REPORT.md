# Stage 8A.W4.2 — Boot Health & Safe Mode

2026-12-04. SOURCE NOT APPROVED. Фізичний пристрій не змінювався. Базовий W4.1 ZIP перевірено за SHA-256 manifest; наданий користувачем історичний звіт Mac збережено в `evidence/w41-macos-build-report.json` (application 573664 Б, Loader 282928 Б, LittleFS 1024000 Б). Це не розміри W4.2.

## Реалізація

- `include/geekdesk/BootHealth.h`: 5 32-бітних слів RTC RAM із magic, кількістю спроб, прапорцями підтвердження та Safe Mode, CRC-32. Зміщення 96 слів; перші 32 зарезервовані eboot. Запис перевіряється зчитуванням. CRC виявляє випадкове пошкодження, не є криптографічним захистом. SDK `REASON_DEFAULT_RST` використовується як сигнал холодного/початкового запуску; будь-яка інша або невідома причина — warm path. На cold start запис перевизначається. Не більше трьох послідовних непідтверджених спроб; третя запускається у Safe Mode, warm reset зберігає блокування, успішний звичайний запуск скидає лічильник до 1. Невалідний warm record, помилка читання/запису або невідповідність readback блокують STA trial. За невдалого RTC-запису блокування гарантовано лише в поточному процесі; повторний запуск може побачити старий запис. RTC не є енергонезалежним і не є журналом rollback.
- `RecoveryCore.h`: обмеження діє в приватному Recovery-профілі. Перевіряються AP-режим, IP 192.168.4.1 та внутрішній прапорець запуску HTTP-сервера. Потрібні 30 с програмних спостережень, перерва між ними не більше 5 с. Втрата AP/IP або довга пауза до підтвердження скидає інтервал. `AP_STABLE` означає програмне підтвердження, не RF/клієнтську перевірку і не постійний runtime health monitor. Після підтвердження, якщо не Safe Mode, дозволено колишній RAM-only Wi-Fi trial. Safe Mode status-only; не приймає STA trial навіть після стабілізації. За помилки AP повторна спроба через 2 с без автоматичного reset. `GET /status` повертає `boot_health`, `boot_cause`, `boot_attempts`, `rtc_ok`, `trial_allowed`; не повертає секретів. Обидва режими зберігають попередні авторизацію, приватний AP, обмеження HTTP, відсутність TLS та відсутність запису домашніх credentials.
- `src/main.cpp`: приватний профіль стартує до GPIO/LittleFS тільки за чинного `canStart()` (реальна/конфігурована Flash 4 МіБ, hardware not approved), інакше повертається без штатного запуску. Публічний профіль `GD_RECOVERY_PRIVATE=0`, `GD_VERIFIED_HARDWARE=0` незмінний. Немає автоматичного переходу зі штатного режиму на Recovery, немає bootloader fallback, не змінено дисплей, тривоги, погоду, LittleFS чи Loader runtime. Версія LocalAdmin та build metadata W4.2.

## QA

- Boot Health policy: 109/109 Native і UBSan, включно з wrap, паузою в спостереженнях, невалідним CRC, RTC I/O, підтвердженням та повторними reset. Recovery Policy 60/60 кожний. Fake radio/RTC adapter 39/39 кожний (W4.1: 17); перевірено блокування trial до підтвердження, лічильник, Safe Mode, cold start, відновлення AP після втрати IP. Host fakes не є доказом SDK/RF/RTC поведінки плати.
- Main Native/UBSan: 448/448 кожний плюс live-probe fixture. Loader Native/UBSan: 133/133 кожний. Python tests/ 49/49, tools/ 40/40 (явний перелік чотирьох host-модулів). Target-dependent test_patch_esp8266_core не запускався, відсутній pinned Core. Логи `QA-*-stage8AW42.log`.
- W4.2 target build: `BLOCKED_TOOLCHAIN`. Реальний ELF, RAM, розмір і API сумісність нового коду не перевірено. Не створено бінарників.

## Компіляція на Mac

```
source ~/.geekdesk-env/bin/activate
python3 tools/build_wifi_recovery.py
```

Очікуваний `BOOT_HEALTH_BUILD_PASS`, `recovery_profile: PRIVATE_RAM_ONLY_BOOT_HEALTH`. Лише build gate, не дозвіл на встановлення. Надсилати JSON, не приватний workspace, credentials, ключі або похідні образи. Не виконувати upload, OTA, uploadfs, write/erase. Наступний етап після цільової компіляції: 8A.W4.3 Persistent Provisioning (контрольована конфігурація та майбутній normal-mode fallback); 8A.W4.4 Secure OTA, фізичне відновлення і Flash layout лишаються відкритими. Жодна RTC політика не відновлює пристрій, якщо eboot або активний бінарник не стартує.

SDK: https://arduino-esp8266.readthedocs.io/en/3.1.0/libraries.html (RTC user memory); https://arduino-esp8266.readthedocs.io/en/stable/ota_updates/readme.html (eboot first 128 bytes).
