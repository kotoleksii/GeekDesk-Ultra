# Stage 8A.W5.1 — Unified Runtime & Recovery

**SOURCE NOT APPROVED; installation BLOCKED.** База W4.4. Отриманий звіт Mac збережено в `evidence/w44-macos-build-report.json`: Recovery 378464 Б, штатний профіль 570128 Б, Loader 282928 Б; W4.4 target verification NOT_RUN.

## Реалізація

- `UnifiedBoot.h`: політика вибору Blocked/Recovery/NormalStart; обидва Flash size повинні дорівнювати 4 МіБ для приватного Unified. Public профіль без ключів і без дозволу hardware не запускається. Приватний Unified з hardware gate 0 не запускає GPIO, FS чи normal services. Окремий Recovery-only режим збережено для історичних сценаріїв.
- `RecoveryCore.h`: `beginHealth()` відокремлено від `activate()`. Один RTC-запис на boot; повторна ініціалізація відхиляється. Штатний профіль може спостерігати стабільність через той самий Health. Safe Mode збережено. `src/main.cpp`: за майбутнього дозволу hardware спочатку читається конфігурація, STA/IP очікуються до 20 с; за помилки preflight чи timeout виконується fallback до AP перед стартом дисплея, HTTPS та NTP. Тимчасові token/admin password очищаються. На шляху approved preflight LittleFS вже може бути змонтований; Recovery не звертається до нього. Після запуску штатного режиму автоматичний перехід при втраті мережі ще не реалізовано, щоб не переривати відображення тривог. Boot health штатного режиму вимірює sampled link/IP + ready, не доводить правильність дисплея чи сервісів.
- `OtaPolicy.h`, `ota_verify.py`: role 2 для Unified, role 1 для Recovery-only, невідповідна роль відхиляється навіть за коректного підпису. OTA приймання лишається лише на Recovery AP, без запису/активації. Тестовий ключ новий для кожної локальної збірки. Не реалізовано стійку release authority/anti-rollback.
- `build_wifi_unified.py`: окремий build-only сценарій; public normal контрольний бінарник і private Unified `application`. Paired manifest/Loader pin прив'язані до Unified та його LittleFS. JSON `UNIFIED_HARDWARE_GATED`, `normal_runtime_enabled=false`, `fallback_scope=BOOT_ONLY`, `target_runtime_verification=NOT_RUN`, `ota_verification.scope=UNIFIED_RECOVERY_DRY_RUN_ONLY`. Вихідні публічні заголовки секретів залишено вимкненими.

## QA

- `run-unified-tests.sh`: 84/84 Native, 84/84 UBSan (матриця профілів, Flash size, safe state, STA timeout, wraparound, GDO1 role).
- `run-recovery-tests.sh`: 109 Boot Health + 60 Recovery Policy + 52 fake adapter у кожному режимі. Нові тести shared record, no double begin, warm boot після normal observation.
- `run-ota-tests.sh`: 972/972 для кожної ролі і кожного режиму, включно з підписаними cross-role envelopes (OpenSSL host bridge).
- Основні Native/UBSan PASS; provisioning 740/740 і Loader 133/133 в кожному режимі. Python 49/49 основний, 54/54 tools. Журнали `QA-*stage8AW51.log`. Target build реально викликано; `BLOCKED_TOOLCHAIN` (PlatformIO недоступний). Патч pinned Core на цьому етапі не перевірено. Ніяких фізичних операцій не виконано.

## Компіляція на macOS

```
source ~/.geekdesk-env/bin/activate
python3 tools/build_wifi_unified.py
```

Очікується `UNIFIED_BUILD_PASS`; надіслати лише JSON. Не поширювати private directory, keys, envelopes, binaries. Не встановлювати.

## Межі

W5.1 — об'єднання boot paths, а не кваліфікована фінальна прошивка. Normal branch лишається заблокованою (`GD_VERIFIED_HARDWARE=0`), не перевірена навіть на host інтеграції реального дисплея. 20 с — самостійно обраний інтервал для boot-only STA; не виміряний на платі. Normal runtime не має власного OTA endpoint. RTC confirmation не гарантує rollback. Persistent Wi-Fi досі host-only/target read-only, фізичний запис та незалежне відновлення не вирішені. Наступний пріоритет після цільової компіляції — постійна release authority, завершення безпечного provisioning, реальна стратегія recovery/installation; не розблоковувати hardware gate за build report.
