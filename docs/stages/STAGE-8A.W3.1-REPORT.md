# Stage 8A.W3.1 — Migration Loader diagnostic implementation (2026-12-04)

SOURCE NOT APPROVED. Окремий ESP8266 source target додано в `migration-loader/`. Це діагностичний каркас, не реалізований firmware installer. Модель/версія підтверджені в W3, фактична заводська OTA місткість, Flash layout, backup та independent recovery — невідомі.

## Зміни

- AP-only приватний доступ з локально згенерованим ключем; fail closed за відсутності/некоректності конфігурації або помилки AP. WPA2 ізоляція на рівні мережі, не TLS.
- Діагностика розмірів Flash, sketch, free sketch space та heap; JSON з явними невідомими layout/recovery й жорстким BLOCKED.
- Окремий build target, hardware assumptions позначено; main firmware untouched, GD_VERIFIED_HARDWARE=0. Компіляційний guard забороняє GD_LOADER_WRITE_ENABLED != 0. Немає update/write endpoint чи автоматичного форматування.
- Native/UBSan: 22 loader checks кожний, повні main suite exits 0 кожний. Python main 49/49 + 1 credential generator test. QA logs у корені. PlatformIO та Xtensa toolchain відсутні, target build не виконано; розмір і AP behavior невідомі. Фізичний пристрій не використовувався.
- Пакет не містить локального ключа, прошивального бінарника чи backup.

## Наступний gate

W3.2: відтворювана target build обох targets та перевірка фактичного loader binary budget. Планувати signed image admission, безпечне розгортання LittleFS та незалежне відновлення. Не встановлювати навіть діагностичний Loader до апаратних/міграційних передумов. Зміна доступної області flash не вважається підтвердженою за одними SDK показниками. Не запускати upload.
