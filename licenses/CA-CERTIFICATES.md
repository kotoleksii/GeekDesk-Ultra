# Походження CA trust store

`assets/certs.ar` містить 167 публічних CA-сертифікатів зі звіту Mozilla Included CA Certificate Report. Архів згенеровано 2026-11-28 генератором CertStore з ESP8266 Arduino Core.

- Джерело генератора: [esp8266/Arduino](https://github.com/esp8266/Arduino/blob/ec1d3a5fd42ebbe892fa8a9349ef907359acbba5/libraries/ESP8266WiFi/examples/BearSSL_CertStore/certs-from-mozilla.py)
- SHA-256 вихідного генератора: `6cae11c8d1ee85e767190492edf05d0dd211bc04be97fe838d1f3f9fbec77419`
- Джерело сертифікатів: [Mozilla Included CA Certificate Report](https://ccadb.my.salesforce-sites.com/mozilla/IncludedCACertificateReportPEMCSV)
- SHA-256 архіву: `23346400948bf6aff56337605dfeaee0bf11222050b1ec4208d1e309157827ed`
- Сертифікати є публічними trust anchors; облікових даних, клієнтських сертифікатів або приватних ключів у ньому немає.

Зафіксований генератор збережено в `tools/certs-from-mozilla.py` для майбутнього оновлення trust store. Він використовує Xtensa GNU `ar` із цільового ESP8266 toolchain. macOS `/usr/bin/ar` може створити порожній архів із цих DER-файлів, тому його не можна використовувати. Збірка бере архів із workspace і не звертається до мережі. Оновлення коренів — окрема зміна: згенерувати архів, перевірити кількість CA, оновити `assets/certs-manifest.json` і повторити CA, LittleFS та цільові перевірки.
