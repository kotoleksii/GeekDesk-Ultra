# Windows transfer package manifest

Статус: Stage 8A.2 BLOCKED на USB enumeration; firmware NOT APPROVED; `GD_VERIFIED_HARDWARE=0`. Архів переносить повний текстовий вихідний проєкт, конфігурацію, тести, локальні ресурси та звіти для продовження в Codex на Windows.

Включено: firmware/web source, PlatformIO configuration, tests and helper tools, design/assets, AGENTS.md, всі Stage 7C/8A звіти й QA журнали, hardware facts, recovery/backup manifests, Windows handoff та continuation prompt. Архів містить публічний CA trust archive `assets/certs.ar`.

Виключено: `.pio`, `.platformio-core`, `.venv-platformio`, інші локальні кеші, `__pycache__`, `.DS_Store`, приватні ключі/локальні credentials, factory backup, зібрані firmware/LittleFS `.bin` файли та історичний SHA список саме цих бінарників. Попередні DOCS-ONLY package checksum-файли не включено, бо цей пакет має власний перелік хешів. Вихідні build manifests та source input checksum file збережено.

ZIP є source handoff, не прошивальним пакетом. У ньому немає фізичної резервної копії й немає нового бінарника. Windows build або hardware qualification не виконувалися. Внутрішній `WINDOWS-TRANSFER-SHA256SUMS.txt` перевіряє всі інші файли архіву; зовнішній `.zip.sha256` — сам ZIP.

Files in ZIP (including this manifest and the checksum list): 213.
