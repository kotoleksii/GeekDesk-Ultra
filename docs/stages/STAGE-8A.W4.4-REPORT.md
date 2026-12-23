# Stage 8A.W4.4 — Secure OTA Verification (dry-run)

**SOURCE NOT APPROVED; installation BLOCKED.** Базою є W4.3 та наданий користувачем `evidence/w43-macos-build-report.json`: штатний профіль 570128 Б, Recovery 370256 Б, Loader 282928 Б. Це історична компіляція, не вимірювання W4.4.

## Реалізація

- `OtaPolicy.h`: GDO1, 48 байтів маніфесту (magic, role=Recovery-only, profile=esp12e-4m1m, reserved=0, big-endian revision, image length, SHA-256), 256 байтів RSA-2048 PKCS#1 v1.5 підпису маніфесту, потім образ. Максимум 1044464 Б образу. Ревізія > 1 (експериментальний фіксований floor). Перевірка E9 — базова, не повна валідація ESP image.
- `OtaBearSSL.h`: вбудований тестовий публічний модуль RSA, exponent 65537; перевірка підпису через BearSSL RSA verifier і порівняння SHA-256, потокове хешування образу блоками 512 Б. API `br_rsa_pkcs1_vrfy_get_default`, `BR_HASH_OID_SHA256`; джерело: https://bearssl.org/apidoc/bearssl__rsa_8h.html .
- `RecoveryCore.h`: авторизований POST `/ota-verify` лише через приватний Recovery AP, лише після Boot Health і поза Safe Mode. Строгий Content-Length, binary body, відхилення неоднозначних заголовків, ліміт 60 с на читання і 2 с idle, окремий короткий дедлайн заголовка. Відповідь `SIGNATURE_AND_HASH_MATCH_ONLY`; відсутні Flash writer, Update, reboot, filesystem mount та activation. Ліміт читання не є доказом дедлайну SDK/RSA/response. Уже буферизовані зайві байти відхиляються; пізні TCP байти не є частиною оголошеного тіла та з'єднання закривається.
- `tools/build_wifi_ota.py`: build-only; окремі штатний і Recovery профілі, тестова RSA authority у новому приватному каталозі, вбудовування лише публічного модуля, підпис контрольного envelope з власним Recovery образом (ревізія 2 для тесту, не номер релізу), локальна перевірка, видалення тестового приватного ключа (не secure erase), окремий існуючий paired manifest для Loader. Не друкує секрети. Публічний OtaLocal.h вимкнено. Старий build_wifi_recovery.py лишено для історичного сценарію без нового authority.

## QA

`run-ota-tests.sh`: 969/969 Native та 969/969 UBSan (OpenSSL host bridge і симульований Wi-Fi/RTC). Тести включають зміну кожного байта маніфесту/підпису, сторонній підпис, коректно підписану стару ревізію, пошкодження образу, усічення, надлишок, завеликий Content-Length, відсутність авторизації, Safe Mode. Це не виконання BearSSL на реальному ESP8266. Регресії: основний Native/UBSan PASS, Provisioning 740/740 у кожному режимі, Loader 133/133 у кожному, Recovery/Boot Health 208/208 у кожному. Python основний 49/49; інструменти 49/49 (окремо заблоковано тест ESP8266 Core через відсутність pinned source). Target build BLOCKED_TOOLCHAIN. Журнали QA-*stage8AW44.log.

## Компіляція на macOS

```
source ~/.geekdesk-env/bin/activate
python3 tools/build_wifi_ota.py
```

Очікуваний gate `OTA_VERIFY_BUILD_PASS`, `ota_verification.status=LOCAL_TEST_SIGNATURE_VERIFIED`, `target_verification=NOT_RUN`. Надсилати лише JSON; private workspace, envelope, keys і binaries не поширювати. Не виконувати OTA/upload.

## Межі та наступні задачі

Не реалізовано довготривалу release authority/rotation, durable anti-rollback, staging/запис, browser UI, повноцінну перевірку формату образу, штатний fallback до Recovery чи фізичну верифікацію. GDO1 роль і профіль є підписаними твердженнями, а не незалежним доказом характеристик пристрою. Тестова authority нова при кожній збірці, не годиться для постійних оновлень. Recovery private AP без TLS; обмеження часу та heap/stack RSA потрібно виміряти на стенді. Збережено hardware gate 0, нормальний профіль не схвалено. LittleFS не включено в GDO1; існуючий paired manifest Loader лишається окремим. Наступний етап після target build: unified runtime, довготривала release authority і реальна qualification стратегії recovery до дозволу на запис.
