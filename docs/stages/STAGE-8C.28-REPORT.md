# Stage 8C.28 — доступна навігація LocalAdmin

**Статус: SOURCE CANDIDATE / TARGET BUILD PASS / NOT APPROVED FOR INSTALL.** `GD_VERIFIED_HARDWARE=0`; фізичну Flash не читали й не змінювали.

## Зміни

- Виділений пункт навігації LocalAdmin тепер визначається адресою (`location.hash`), а не лише кліком.
- Початкове посилання, `hashchange`, browser back/forward і перехід на збереження змін синхронізують `aria-current="location"` та візуальне виділення.
- Якщо hash веде поза розділи навігації, активний пункт знімається; за адреси без hash активна «Дисплей».
- Хвилинне оновлення стану лише у видимій вкладці та 8-секундний timeout збережені.

## Перевірки

- JavaScript обох сторінок синтаксично перевірено: **2/2**.
- Node перевірка навігації: **4 сценарії** — пряме відкриття розділу, зміна hash/history, hash поза меню, старт без hash.
- `./run-native-tests.sh`: **557/557**, включно з одним тестом очищення чутливого буфера.
- `./run-ubsan-tests.sh`: **557/557**.
- `./build-candidate.sh`: **PASS**; target ELF/size, образ LittleFS та payload readback пройшли.
- Firmware byte-identical до C27: **635 696 Б**, SHA-256 `d52aed1fe05a6bb0b06e1be4aadaf3f2ca6c78560394f784a297adb8ec60dd56`.
- OTA application slot: **631 547 / 1 044 464 Б**; IRAM **28 915 / 32 768 Б**; static DRAM **45 456 Б**, `.noinit` **56 Б**.
- LittleFS: **1 024 000 Б**; усі **11/11** allowlisted-файлів прочитані й збігаються байт у байт. Image SHA-256 `d8a863870623eac677bb97dca4f6effbb0551bcdbd758f5a7e4347fbafa64bd6`.

## Межі

Кандидат не встановлено. Реальне озвучення в браузерах і screen reader, фізичний TFT та довгий soak не перевіряли. Поточний target build залишає `GD_VERIFIED_HARDWARE=0`.

