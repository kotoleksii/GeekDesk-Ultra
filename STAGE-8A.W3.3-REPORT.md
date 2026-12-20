# Stage 8A.W3.3 — Admission dry-run, SOURCE NOT APPROVED (2026-12-04)

## Результат

Розроблено першу частину захищеного інсталятора: приймання точного образу без запису Flash. Під час build-only збірки Mac спочатку будує main W1, перевіряє публічний LittleFS через попередній readback gate, створює локальний канонічний маніфест (модель, factory version, profile, hardware_verified=false, розмір, SHA-256), підписує його RSA-2048/SHA-256, перевіряє підпис відносно локально створеного ключа і генерує фіксований pin для Loader. Це локальний самопідписаний контур довіри, не підпис виробника або незалежна release authority. Приватний ключ видаляється після локальної операції (не гарантоване фізичне стирання). Ключі AP й admission окремі та випадкові; не публікувати private workspace або бінарник Loader.

Loader замість ESP8266WebServer використовує WiFiServer і обмежений HTTP/1.1 parser: GET / або /status, POST /verify, окремий admission header, Content-Length та application/octet-stream. Обмеження header 1024 Б, буфер body 512 Б, idle 3 с і read deadline 30 с (не виміряний загальний SDK/TCP deadline). Перевіряє точну довжину, базовий E9, фізичний/сконфігурований розмір Flash, SDK-reported space, цільові бюджети, SHA-256 через BearSSL. Повертає PIN_MATCH_ONLY або відмову; timeout, disconnect або невідповідність можуть закрити з'єднання без відповіді. Буфер header стирається при виході. Один запит на з'єднання. Прийняті дані відкидаються; немає Update, FS mount, erase, commit, reboot, OTA або Wi-Fi deployment LittleFS. HTTP не є TLS; WPA2 AP та окремий admission key — не взаємна автентифікація або захист від скомпрометованого локального клієнта. На пристрої немає RSA verification або загальної підтримки довільних підписаних образів: лише pin точного локального build.

Ціль 307200 Б зберігається. Попередні W3.2 300816 Б loader та 568608 Б application — виміряні користувачем на Mac, не W3.3. W3.2 звіт збережено без шляху приватного каталогу. Нова цільова компіляція тут заблокована: PlatformIO відсутній; фактичний розмір, heap/stack, SDK response timeout і AP ще не перевірені. ESP8266 Arduino Core 3.1.2 декларації WiFiServer::accept і br_sha256_* перевірені за вихідними заголовками, не компіляцією. Main W1 code/assets/config не змінено; hardware gate 0.

## QA

- 22 попередні policy + 77 admission checks, окремо Native C++11 та UBSan (host SHA-256 adapter OpenSSL EVP; target BearSSL не виконано).
- 13 Python: справжня локальна RSA/signature перевірка на синтетичних образах, відхилення зміненого образу/маніфесту/підпису/чужого ключа, mocked build orchestration; 12 попередніх build tests, 1 credentials test, 49 main Python tests.
- `QA-target-stage8AW33.log`: BLOCKED_TOOLCHAIN. Нових .bin немає. Host tests не перевіряють TCP transport on target; basic E9 не є повною валідацією ESP image. Встановлення завжди BLOCKED.

## Наступний крок

На Mac, у корені розпакованого нового пакета, з активованим попереднім PlatformIO 6.1.18:

```sh
python3 tools/build_wifi_admission.py
```

Або `python3 tools/build_wifi_candidate.py` (сумісна точка входу; `--loader-only` більше не підтримується, оскільки потрібен fresh application pin). Потрібен OpenSSL CLI. Надіслати лише JSON stdout, не private directory, ключі, бінарники або журнали з секретами. Якщо OVER_BUDGET, оптимізувати після фактичного розміру. ADMISSION_BUILD_PASS не означає, що Loader був встановлений або пройшов network QA. Заводський пристрій не підключати й не оновлювати.

Після target build: незалежне recovery, підтвердження flash layout, план безпечного запису/активації та LittleFS/provisioning. Не дозволяти запис, доки не виконані необхідні ворота. Окремо потрібно вирішити розгортання основної прошивки, яка все ще має GD_VERIFIED_HARDWARE=0.

API reference: https://github.com/esp8266/Arduino/blob/3.1.2/libraries/ESP8266WiFi/src/WiFiServer.h ; https://github.com/esp8266/Arduino/blob/3.1.2/tools/sdk/include/bearssl/bearssl_hash.h
