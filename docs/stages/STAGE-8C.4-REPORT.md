# Stage 8C.4 — Wi-Fi Deployment Client (HOST CANDIDATE, NOT APPROVED)

База — Stage 8C.3, успішна цільова збірка MacBook, ревізія 8 (Unified 623520 Б, Loader 290608 Б). Користувач обрав Wi-Fi-only, без UART. 8C.4 — зміна лише хостових Python-інструментів та документації. Повторна компіляція та резервування релізної ревізії не потрібні. Фізичний пристрій не опитувався і не змінювався в цьому середовищі.

## Реалізація

- `tools/wifi_deployment_client.py`: стандартна бібліотека Python + наявний OpenSSL CLI. Відтворює перевірки 8C.3, повторно перевіряє paired admission manifest і GDO1 release manifest/signature/envelope, відповідність наявному локальному публічному ключу, ревізії, структурі та хешам образів. Не читає приватний ключ і не викликає reserve. Автоматично знаходить лише один успішний приватний workspace `.geekdesk-8c3-*`; за неоднозначності вимагає `--workspace`.
- `factory-check`: лише GET `/v.json` та `/space.json`, RFC1918 IPv4, без перенаправлень або POST. Це перевірка заявлених моделі, версії та місткості файлової системи; не вимір фізичної Flash або доступної OTA.
- `loader-check` та `backup`: майбутні read-only дії для вже завантаженого, окремо погодженого Loader, адреса 192.168.4.1. Потрібно явно вказати `--read-post-loader`, admission key вводиться через getpass. Перевірка status, розміру sketch, DIO, кандидатної геометрії та обох pin-образів. `/verify`, `/verify-fs` відкидають payload після RAM-only перевірки. Подвійний `/factory-read` export з перевіркою SHA-256 та приватними правами; не перезаписувати первинний export. Не запускати ці дії зараз: Loader на GeekMagic не встановлений. HTTP не TLS; identity поля та pin check не становлять криптографічної атестації пристрою. Не передавати ключ або дамп у чат.
- `wifi_rehearsal_server.py`: локальний HTTP peer на 127.0.0.1, випадковий порт та тестовий admission key. Реальний транспорт, сувора послідовність begin/block/prepare/activate, перевірка digest/offset/довжини, відмови. Відсутність автоматичних retry при втраті зв'язку/ACK. Дві окремі сесії install і restore; simulated activation не здійснює запис чи перезапуск ESP8266. FS для restore синтетична. Це перевірка хостового протоколу, а не емуляція SDK Flash/eboot, не доказ реального rollback.
- Фізичний LoaderTransport має allowlist лише status/factory-read/verify/verify-fs. Session transport жорстко спрямовано на IPv4 loopback; CLI не має дій physical upload/write/activate. Наявний target 8C.3 gate IMMUTABLE_ZERO, штатний hardware gate, provisioning, дизайн та Release Authority не змінено. Немає живого factory multipart uploader; необхідна окрема кваліфікація кандидата з write/activate та рішення користувача щодо ризику першого OTA.

## QA (виконано в контейнері)

- Нові тести `test_wifi_deployment_client.py`: 10/10; всі tools 108/108 (включаючи нові). Live UkraineAlarm та standalone Core patch test виключено. Реальні OpenSSL RSA-підписи з тимчасовим тестовим ключем, невірний підпис, envelope mismatch, невірний ключ, digest, offset, рання активація, зупинка без retry, захист фізичних write routes.
- Повний CLI `rehearse` із фактичним ZIP Ultra-V9.0.50, синтетичними структурно валідними кандидатними app/Loader і синтетичною FS, тимчасовим RSA-ключем: install 406 HTTP запитів, restore 889. Див. QA-client-integration-stage8C4.log. Не використано приватні образи чи ключ MacBook.
- Native/UBSan не повторювалися, оскільки firmware/Loader source та build scripts не змінено; попередні журнали 8C.3 історичні. Немає цільового toolchain або фізичної перевірки. Патч Arduino Core не змінювався.

## MacBook: без повторної компіляції

Розпакувати новий архів 8C.4 в окрему папку. Не видаляти приватний workspace `.geekdesk-8c3-*` у домашньому каталозі. У корені 8C.4:

```sh
source ~/.geekdesk-env/bin/activate
python3 tools/wifi_deployment_client.py rehearse --factory-zip "$HOME/Downloads/FW-Smalltv-Ultra-V9.0.50.zip"
```

Очікується `stage: 8C.4`, `source_build_stage: 8C.3`, `release_revision: 8`, `client_gate: HOST_CLIENT_PASS`, `paired_signature: REVERIFIED`, `ota_signature: REVERIFIED`, обидві rehearsal сесії PASS, physical_write BLOCKED. Якщо `SPECIFY_WORKSPACE`, виконати `ls -dt ~/.geekdesk-8c3-*/` та вибрати каталог успішної ревізії 8; додати `--workspace "..."` до команди. Не надсилати приватні каталоги. Додатково можна виконати лише GET діагностику (GeekMagic у тій самій Wi-Fi мережі):

```sh
python3 tools/wifi_deployment_client.py factory-check --factory-zip "$HOME/Downloads/FW-Smalltv-Ultra-V9.0.50.zip"
```

Не натискати Update, не запускати loader-check/backup до окремого погодження. Зберегти заводський ZIP. Надіслати лише JSON. Не створювати нову Release Authority. 8C.4 — HOST CLIENT, NOT APPROVED; pre-loader backup недоступний, реальна OTA capacity невідома, немає незалежного recovery. Наступний етап — окремий фізичний кандидат із явною політикою першого OTA, реальним transport і staged activation. Навіть успіх rehearsal не усуває ризик brick без UART.
