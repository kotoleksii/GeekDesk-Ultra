# Windows handoff — GeekDesk Ultra Stage 8A.2

Дата підготовки: 2026-12-04. Статус прошивки: **NOT APPROVED**. `GD_VERIFIED_HARDWARE=0`.

## Що містить цей пакет

Це переносна копія актуального вихідного проєкту: код, PlatformIO конфігурація, веб-ресурси, локальні тести, інструменти, попередні звіти та QA журнали. ZIP навмисно не містить локальних середовищ PlatformIO/Python, зібраних `firmware.bin`/`littlefs.bin`, резервної копії Flash, локальних облікових даних або приватних ключів. Стара Stage 8A.1 збірка залишається історичним доказом у звіті; її бінарники не додаються для запобігання випадковому використанню. Публічний Mozilla CA trust archive `assets/certs.ar` є вихідним ресурсом і включений.

Проєктова папка не містить Git metadata; архів є знімком файлів без історії комітів. Платформу й бібліотеки зафіксовано в `platformio.ini`. Windows середовище PlatformIO у цьому пакеті не встановлено й на Windows не перевірялося.

## Поточний стан обладнання

Повторні macOS перевірки 2026-12-02 і 2026-12-04 показали лише вбудовані USB шини; зовнішній пристрій і USB-UART порт не з’явилися. VID/PID, COM-порт, MCU, JEDEC ID та фізичний розмір Flash невідомі. Жоден порт не відкривався, `chip_id`, `flash_id` і `read_flash` до плати не запускалися, резервної копії немає. Flash не стиралася й не записувалася. Stage 8A.3 і Stage 8B не розпочато.

## Відкриття на Windows

1. Повністю розпакуйте ZIP. Відкрийте отриману папку `GeekDesk-Ultra-Stage8A-WINDOWS-TRANSFER-SOURCE-NOT-APPROVED` у ChatGPT desktop → Codex. Увійдіть у той самий акаунт. Якщо цей старий Codex-тред не з’явився, створіть новий Codex-тред і вставте `WINDOWS-CONTINUATION-PROMPT.txt`.
2. Для інвентаризації відкрийте Device Manager і перевірте `Ports (COM & LPT)`, `Universal Serial Bus controllers` та `Other devices`. Якщо пристрій з’явився, зафіксуйте назву, COM-номер і VID/PID. Не надсилайте серійний номер, якщо він показаний окремо.
3. Або запустіть PowerShell як звичайний користувач:

```powershell
Get-PnpDevice -PresentOnly |
  Where-Object { $_.Class -in @('Ports', 'USB') -or $_.FriendlyName -match 'Serial|UART|CH340|CP210|FTDI|USB' } |
  ForEach-Object {
    $ids = (Get-PnpDeviceProperty -InstanceId $_.InstanceId `
      -KeyName 'DEVPKEY_Device_HardwareIds' `
      -ErrorAction SilentlyContinue).Data
    [PSCustomObject]@{
      Status = $_.Status
      Class = $_.Class
      Name = $_.FriendlyName
      HardwareIds = $ids -join '; '
    }
  } | Format-List
```

Надішліть лише `Name`, COM-номер і VID/PID. Якщо немає однозначного USB-UART пристрою, нічого не вибирайте навмання й не запускайте esptool. Після підтвердження порту дозволена лише read-only ідентифікація `chip_id`/`flash_id`; обсяг Flash не можна виводити з build profile 4M1M.

## Межі безпеки

Не виконуйте `upload`, `uploadfs`, `erase_flash`, команди запису чи OTA. Не натискайте BOOT/RESET і не змінюйте GPIO. Не встановлюйте `GD_VERIFIED_HARDWARE=1`. Не створюйте backup за припущеним розміром; майбутні дампи зберігати окремо від вихідного проєкту та звичайних ZIP. Помилка мережі не означає відбій повітряної тривоги.
