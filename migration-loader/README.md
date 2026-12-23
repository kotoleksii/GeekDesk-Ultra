# Stage 8C.5 private first-install profile

**Stage 8C.5 — SOURCE NOT APPROVED.** Приватний first-install Loader та Unified Recovery із підписаним firmware-only OTA; публічні профілі лишаються заблокованими. Нова локальна компіляція: `python3 tools/first_install.py build --factory-zip PATH`. Фізичні дії лише окремо після перевірки build і прийняття ризику Wi-Fi-only. [Звіт](../docs/stages/STAGE-8C.5-REPORT.md). Попередні записи нижче історичні.

**Stage 8C.2 — поточний SOURCE NOT APPROVED (partial).** DIO / 4 MiB / 40 MHz, pinned offline factory ZIP, оцінка переходу 4M3M→4M1M, авторизований read-only post-Loader export кандидатної старої FS. Build-only `python3 tools/build_wireless_deployment.py --factory-zip PATH`. Target BLOCKED_TOOLCHAIN; physical write/activation та network write routes DISABLED. Повна передміграційна копія й незалежне відновлення відсутні. [Звіт](../docs/stages/STAGE-8C.2-REPORT.md).

**Stage 8A.W5.4 — поточний SOURCE NOT APPROVED.** Уніфіковано кандидатні режими DOUT / 4 MiB / 40 MHz; додано строгий offline parser двох E9-образів Arduino Core 3.1.2, CRC, XOR, padding, меж сегментів та порівняння eboot секторів усіх трьох бінарників. `python3 tools/build_wifi_qualification.py` — build-only із наявною Release Authority. `QUALIFICATION_BUILD_PASS` означає лише валідність кандидатних файлів. Host 8 нових Python тестів, tools 84/84, main 49/49, Native/UBSan main, Loader і Recovery PASS; target BLOCKED_TOOLCHAIN. W5.3 Mac build PASS із header mismatch — історичний. Фізичний запис, HTTP writer та eboot activation заблоковано. Див. [звіт W5.4](../docs/stages/STAGE-8A.W5.4-REPORT.md).

**Stage 8A.W5.3 — історичний SOURCE NOT APPROVED (Mac build PASS; header mismatch).** Installer Core: секторний staging обох pin-образів, readback SHA-256, FF-padding, копіювання LittleFS та підготовка лише пропозиції commit. ESP8266 SDK adapter compile-only, write gate 0, HTTP write routes/RTC activation відсутні. Build-only `python3 tools/build_wifi_installation.py` використовує наявну Release Authority, додає `wireless_installer` з порівнянням заголовків та кандидатною розміткою. Host 170/170 Native і UBSan, Python tools 76/76, main 49/49; target BLOCKED_TOOLCHAIN. W5.2 Mac build PASS — історичний. Див. [звіт W5.3](../docs/stages/STAGE-8A.W5.3-REPORT.md).

# GeekDesk Migration Loader — Stage 8A.W3.4

**SOURCE NOT APPROVED. Не встановлювати.** Read-only Flash diagnostics та RAM-only image admission. Не готовий інсталятор; будь-який запис і reboot відсутні.

Збирати тільки з кореня пакета через `python3 tools/build_wifi_admission.py` (PlatformIO 6.1.18, OpenSSL CLI). Спочатку створюється main W1 та LittleFS з readback, далі локальний підписаний manifest v2 і pins обох образів; тільки потім Loader. `GD_LOADER_WRITE_ENABLED=0`; `GD_VERIFIED_HARDWARE=0` main. Згенеровані `loader_local.h`, `loader_image_pin.h`, приватний workspace, секрети і похідні бінарники не публікувати. 4M1M/DOUT/esp12e — припущення candidate build, 300 КіБ не підтверджена factory OTA capacity.

HTTP через приватний AP `GeekDesk-Setup`, без STA; GET `/` та `/status`; POST `/verify` — один raw body, `Content-Type: application/octet-stream`, `Content-Length`, окремий `X-GeekDesk-Admission` key. Образ перевіряється потоком і відкидається. `PIN_MATCH_ONLY` означає збіг лише конкретного pin, не дозвіл на встановлення. HTTP без TLS, відсутній браузерний uploader. Обмеження 1024 Б header, 512 Б chunk, 3 с idle / 30 с read deadline; SDK transport blocking і stack не виміряні. Успішна компіляція не гарантує, що Loader може стартувати після factory OTA. Немає гарантованого rollback. Не використовувати цей endpoint на фізичному пристрої до окремого погодження.

Host checks: `sh migration-loader/run-tests.sh` (OpenSSL dev headers/library, на macOS за потреби OPENSSL_CFLAGS і OPENSSL_LIBS), `python3 -m unittest discover -s tools -p 'test_signed_admission.py'`. Див. `STAGE-8A.W3.3-REPORT.md` у корені.

W3.4: POST `/verify-fs` приймає рівно 1024000 байтів, той самий admission key, потоково перевіряє pinned SHA-256 і відкидає дані. `/status` має candidate_staging_fits; геометрія 4m1m не підтверджує factory layout. `python3 -m unittest discover -s tools -p test_deployment_sim.py` — RAM-only simulation. Запис, reboot, rollback та реальне wireless deployment відсутні. Див. STAGE-8A.W3.4-REPORT.md.

## Stage 8C.3
InstallSession and RTC copy adapter are compile-only. All install/restore/activate routes return BLOCKED; factory export remains post-Loader only. See ../STAGE-8C.3-REPORT.md.
