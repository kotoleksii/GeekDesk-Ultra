# Stage 8B.2 — Air Raid Alert Semantics & Design

Статус: **SOURCE NOT APPROVED / HOST PASS**. Основа — фактичний архів 8B.1 (Mac build 8B.1 не надано). Розробка автономна, без доступу до фізичного пристрою.

## Семантика та джерела

- Постанова КМУ №1092 від **04.09.2026**: жовтий — дронова загроза; червоний — ракетна, ракетно-дронова або масована дронова загроза. Див. https://balakleyamer.gov.ua/?p=44181 та https://www.me.gov.ua/News/Detail/8c4853cc-dea0-4bec-bf71-9c389bfb4d7c?lang=uk-UA . Не виводити рівень з територіального охоплення. Жовтий не є частковою тривогою.
- Реальний провайдер у коді — UkraineAlarm v3, не Alerts.in.ua. Офіційна публічна модель Alert https://github.com/UkraineAlarm/UkraineAlarm-python/blob/master/docs/Alert.md містить region_id, region_type, type, last_update, але не описує поле рівня. Swagger https://api.ukrainealarm.com/swagger/index.html не вдалося відкрити в цьому середовищі. Сторонні інтеграції згадують alertLevel/Red/Yellow (https://my-kiev.com/alerts/history/ та https://github.com/nothing12-glitch/alert.ukraine.map), але це не достатнє підтвердження контракту scoped API. Live не запускався; вбудований mapping Запорізької області порожній, як і раніше.
- Новий `ThreatLevel {Unknown, Yellow, Red}` незалежний від `State` (Active/Partial/Preliminary/Clear/Unknown), scope і свіжості. `Partial` — тільки дочірні території; не має кольору жовтого рівня без окремої підтвердженої класифікації. Active не означає автоматично Red. При TTL, розриві мережі або помилці попередження залишається; застарілість явно показано. Clear тільки після валідного scoped результату. Історична повна тривога не перекласифіковується за дочірньою подією. Старий формат persistence не змінено: рівень після reboot невідомий; окремий дочірній стан сам по собі не зберігається, як і раніше.
- Кандидатний decoder `alertLevel` (точні Red/Yellow) працює лише з явно переданим `verifiedLevelContract=true` у тестах / read-only probe. `AlertService` залишає його вимкненим. Невідомий, null, відсутній рівень — Unknown, не Clear. Red домінує в однаковому scope; змішані exact Yellow + child Red/unknown не узагальнюються як Yellow. Інші типи загроз не отримують жовтого рівня через цю ознаку. Повторне поле рівня у test-enabled decoder відхиляється. Усунено приймання JSON без завершального `]`.
- `tools/test_live_ukrainealarm.py` — існуючий локальний read-only інструмент, секрет вводиться приховано. Нативний probe додатково повідомляє лише `LEVEL_CONTRACT_SAMPLE=RECOGNIZED_NOT_APPROVAL` або `INCONCLUSIVE`; не друкує рівень, відповідь чи токен. Один sample не затверджує schema. Не змінювати provider mapping/contract без доказів.

## Display design

Візуальний орієнтир iOS/macOS: системна ієрархія, стриманий чорний фон, семантичні #FFD60A/#FF453A, Inter, власні монохромні символи (не SF Symbols), без декоративних рамок. 240×240 RGB565, 48 px 4-bit antialias masks (3456 Б), генеруються `tools/generate_alert_icons.py`, використовують існуючий рядковий буфер 160 Б. Основна дія і рівень важливіші за час; територія і годинник внизу. Для Preliminary нейтральний стан, окремий підпис і дія перевірки сповіщень. Для Unknown warning — нейтральний білий, не жовтий. Свіжість та охоплення окремими рядками. Довгі території скорочуються еліпсисом, основна дія повністю вміщується. Нічна палітра не застосовується до warning, brightness floor 35% незмінний. Час — локальний час, не тривалість тривоги; тривалість не вигадується без перевіреного timestamp контракту.

Web status: додано `level`, `lastKnown`, `retained`; UI не показує відбій при stale і не називає child-only попередження жовтим. Вибір жовтого/червоного/невідомого в статичному прев’ю окремий від справжнього API status. Додано 2 PNG до allowlist LittleFS, readback і private build. Статичні кадри отримано з C++ renderer; браузерний DOM перевірено локально, не на TFT.

## QA

- Native та UBSan: AlertState 36/36, UkraineAlarm 97/97, Display 40/40, Weather 49/49 в кожному. Решта основних native/UBSan наборів PASS. 201 температурний випадок, 26/26 PNG збігаються з PPM. Нативний розмір DisplayRenderer 304 Б, ScreenRenderer 472 Б (host, не target). Alert time footer redraw, unchanged warning zero writes, level-only parity, відсутність жовтого кольору в непідтвердженому дочірньому стані.
- Python main 49/49, tools 84/84 без окремого `test_patch_esp8266_core.py` (BLOCKED: відсутній повний pinned Core); HTTP/Chromium offline DOM 30/30. Докладні логи QA-*-stage8B2.log.
- `python3 tools/build_alert_design.py` повернув `BLOCKED_TOOLCHAIN` у цьому середовищі. Mac build ще не виконано. Компіляція на Mac: `source ~/.geekdesk-env/bin/activate` і `python3 tools/build_alert_design.py` (існуюча authority, без init). Очікувано `stage=8B.2`, `build_gate=QUALIFICATION_BUILD_PASS`; це лише структурна кваліфікація. Ревізія 5 за відсутності проміжних збірок, інакше наступний зарезервований номер.
- Hardware gate, Loader, OTA, release authority, provisioning, persistence, фізичний write та installation залишаються без змін. Не запускати upload/uploadfs/OTA; реальний контракт рівнів, GPIO, Flash, backup/recovery, latency і TFT залишаються непідтвердженими. Не використовувати GeekDesk як єдине джерело критичних оповіщень.

## Далі

8B.3 Clock Experience → 8B.4 Weather Experience → 8B.5 Web Control Center → 8B.6 Personalization; provider contract qualification та hardware installation — окремі невирішені завдання.
