# Stage 8A.W4.3 — Persistent Provisioning: transaction candidate

2026-12-04. SOURCE NOT APPROVED. Базовий W4.2 перевірено за його SHA-256 manifest. Отриманий від користувача Mac report W4.2 збережено без приватних даних у `evidence/w42-macos-build-report.json`: Recovery 370256 Б, Loader 282928 Б, FS 1024000 Б. Це історичні розміри, не розміри W4.3.

## Реалізація

- `WifiProvisioning.h`: окремий журнал Wi-Fi (`GDW1`, 112 байтів, little-endian revision, explicit lengths, canonical zero padding, CRC-32). WPA passphrase 8–63 ASCII, SSID 1–32 байти без ASCII control characters. CRC виявляє випадкове пошкодження, не забезпечує криптографічну автентичність. Секрети у LittleFS будуть plaintext; захист від фізичного читання не заявлено. Буфери та об'єкти журналу/пропозиції очищуються через SensitiveBytes.
- `Journal`: два слоти, непарна/парна ревізія, вибір останнього валідного запису; за наявності двох валідних записів різниця ревізій має дорівнювати 1. Порожній журнал відрізняється від пошкодженого та IO error; один валідний запис може відновити доступ у degraded state. Запис лише до неактивного слоту, перевірка exact readback; CAS expected revision, no-op для незмінних credentials, відмова при UINT32_MAX. Невдалий запис або readback — uncertain, блокування повторного commit та видачі credentials до явного load. За невдалого readback новий запис може вже існувати; не заявляємо rollback. Після перезапуску вибирається валідний запис. Перша невдала спроба може залишити corrupt state без попереднього запису. Модель передбачає одного власника журналу; зовнішня конкурентна модифікація не підтримується.
- `Proposal`: одноразове підтвердження саме протестованих credentials та expected revision, STA + IP до 20 с, вікно підтвердження 60 с, скасування/очищення, wrap-safe elapsed. Це портативний транзакційний компонент з mock backend, не підключений до фізичного Recovery endpoint; caller майбутньої інтеграції має авторизувати запит, прив'язати спостереження до конкретного STA trial та контролювати exclusive ownership. Не обіцяє доступності Інтернету.
- `WifiJournalFs.h`: цільовий адаптер лише читає `/gd-wifi-a.bin` та `/gd-wifi-b.bin`, не монтує/форматує FS і не виконує запису. Штатний `provision()` після чинного hardware gate використовує журнал як єдине авторитетне джерело Wi-Fi, legacy JSON лише за Empty. Пошкоджений журнал або помилка відкриття/читання не дозволяють fallback до старих credentials. `exists()` не дає детального статусу IO; поведінка SDK на пошкодженій файловій системі не перевірена. `/local.json` усе ще потрібен для іншої конфігурації/секретів; автоматичної міграції чи видалення старого пароля не реалізовано. У Recovery LittleFS не монтується, Wi-Fi trial RAM-only, Safe Mode незмінний. Немає нового мережевого commit endpoint.
- `build_wifi_recovery.py` будує спочатку окремий `normal-application` (public hardware-gated, без private keys), потім `application` (private Recovery-only) у свіжих локальних каталогах. Якщо normal build не пройшов — pipeline зупиняється. JSON `normal_application.role=PUBLIC_HARDWARE_GATED`, `application_role=RECOVERY_ONLY`, `persistent_provisioning=HOST_TRANSACTION_ONLY_TARGET_READ_ONLY`. Маніфест/Loader pin зв'язані тільки з Recovery application та його LittleFS; не підміняти нормальний бінарник Recovery. Build gate `PROVISIONING_BUILD_PASS` означає тільки build/readback/basic image check, не інтеграцію повного Recovery fallback у normal та не дозвіл на встановлення.

## QA

- `run-provisioning-tests.sh`: 740/740 Native + 740/740 UBSan (1480 перевірок). Включено 112 позицій пошкодження CRC та 112 варіантів усіченого запису неактивного слоту, ambiguous completed write, readback failure, stale CAS, overflow, timeout/one-shot, simulated LittleFS read-only adapter. Mock storage не відтворює всі властивості Flash/LittleFS при power loss.
- `run-native-tests.sh`, `run-ubsan-tests.sh`, `run-recovery-tests.sh`, `migration-loader/run-tests.sh`: PASS. Recovery: Boot Health 109/109, Policy 60/60, fake adapter 39/39 кожний режим; Loader 133/133 кожний режим. Python tests/ 49/49, tools/ 42/42 (build gate, deployment sim, signed admission, recovery private). Нові build profile тести перевіряють порядок, role та recovery-only pin. Target-dependent core patch не запускався.
- W4.3 target build: `BLOCKED_TOOLCHAIN` (PlatformIO відсутній тут); нові бінарники не створено. Фізичний пристрій не підключено і не змінено. `GD_VERIFIED_HARDWARE=0`; installation/Flash write/OTA BLOCKED.

## Компіляція на macOS

```
source ~/.geekdesk-env/bin/activate
python3 tools/build_wifi_recovery.py
```

Очікуваний `PROVISIONING_BUILD_PASS`; надсилати лише JSON report, не приватні файли. Наступне: перевірити окремі профілі, інтегрувати дозволений storage backend та Recovery workflow лише після підтвердження Flash layout/backup/recovery; Secure OTA проектувати й тестувати без фізичного запису. Нормальний автоматичний fallback, перше встановлення, повноцінне persistent Wi-Fi provisioning та безпечна активація залишаються відкритими.

**Наступний звіт користувача (macOS):** `PROVISIONING_BUILD_PASS`; див. `evidence/w43-macos-build-report.json`. Встановлення залишається BLOCKED.
