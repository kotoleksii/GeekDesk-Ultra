# FACTORY-BACKUP-MANIFEST — Stage 8A.2

**Stage 8C.2 — поточний SOURCE NOT APPROVED (partial).** DIO / 4 MiB / 40 MHz, pinned offline factory ZIP, оцінка переходу 4M3M→4M1M, авторизований read-only post-Loader export кандидатної старої FS. Build-only `python3 tools/build_wireless_deployment.py --factory-zip PATH`. Target BLOCKED_TOOLCHAIN; physical write/activation та network write routes DISABLED. Повна передміграційна копія й незалежне відновлення відсутні. [Звіт](../stages/STAGE-8C.2-REPORT.md).

**Статус: BLOCKED / BACKUP НЕ СТВОРЕНО.** Пристрій і його порт не видимі у поточному USB inventory. Фізична Flash ємність невідома.

| Поле | Копія A | Копія B |
| --- | --- | --- |
| Повний діапазон | Не читався | Не читався |
| Початкова адреса | N/A | N/A |
| Розмір Flash | Невідомий | Невідомий |
| Шлях | N/A, файл не створено | N/A, файл не створено |
| SHA-256 | N/A | N/A |
| Незалежний esptool read_flash | Ні | Ні |
| Побайтове порівняння cmp | N/A | N/A |

Резервний каталог і образи не створювалися. Обсяг 4 MB з PlatformIO profile не використовувався як очікуваний Flash size. Backup не підтверджений, заводські дані не аналізувалися, образи не включені до документаційного ZIP.

tools/verify_factory_backup.py перевіряє два різні регулярні файли, очікуваний розмір і незмінність під час хешування; тестовий набір пройшов 7/7. CLI завершує перевірку за SHA-256. Для буквального byte-for-byte порівняння після майбутнього другого незалежного capture додатково виконати cmp -s A.bin B.bin і зберегти лише результат та хеші. Копію B не створювати копіюванням A.

Після фізичного підтвердження розміру майбутні файли мають зберігатися поза проектом, Git і кандидатними ZIP. Каталог обмежити власником, файли після перевірки зробити read-only. Не записувати до журналу вміст backup або секрети.
