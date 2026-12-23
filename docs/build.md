# Збірка

## Перевірки без пристрою

Потрібні Python 3, компілятор C++11, `json-c` і `pkg-config`.

```sh
# Ubuntu або Debian
sudo apt install build-essential pkg-config libjson-c-dev

# macOS
brew install json-c pkg-config
```

```sh
./run-native-tests.sh
./run-ubsan-tests.sh
```

Перший скрипт перевіряє логіку й малювання, другий повторює перевірки з контролем невизначеної поведінки. Перевірка відповіді `/api/status` потребує ArduinoJson і пропускається, доки ви не збирали прошивку.

## Демонстрація налаштувань

```sh
python3 web/demo.py
```

Відкрийте показану адресу й введіть пароль із консолі. Демонстрація працює лише на вашому комп'ютері. Не вводьте в неї справжні паролі чи токени.

## Прошивка ESP8266

Потрібен [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html) і доступ до його реєстру.

```sh
./build-candidate.sh
```

Скрипт збирає прошивку й файлову систему та перевіряє розміри. На пристрій він нічого не записує.

> [!WARNING]
> Публічна збірка має `GD_VERIFIED_HARDWARE=0` і не вмикає обладнання. Виводи екрана й розмітка пам'яті підтверджені не для всіх плат. Запис на пристрій може зробити його непрацездатним; спершу прочитайте [факти про плату](engineering/HARDWARE-FACTS.md) і [план відновлення](archive/FACTORY-RECOVERY-PLAN.md).
