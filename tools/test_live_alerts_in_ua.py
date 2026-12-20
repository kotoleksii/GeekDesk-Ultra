#!/usr/bin/env python3
"""Perform one authenticated, read-only Alerts.in.ua check without saving token or response."""

import getpass
import http.client
import os
import ssl
import subprocess
import sys
import tempfile
import urllib.error
import urllib.request
from pathlib import Path


ENDPOINT = "https://api.alerts.in.ua/v2/iot/active_air_raid_alerts.json"
ROOT = Path(__file__).resolve().parents[1]
MAX_BODY = 4096


class RejectRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, request, response, code, message, headers, new_url):
        return None


class HTTP10HTTPSConnection(http.client.HTTPSConnection):
    """Use the same HTTP version as the ESP8266 Alerts.in.ua client."""

    _http_vsn = 10
    _http_vsn_str = "HTTP/1.0"


class HTTP10HTTPSHandler(urllib.request.HTTPSHandler):
    def https_open(self, request):
        return self.do_open(
            HTTP10HTTPSConnection,
            request,
            context=self._context,
        )


def _opener():
    return urllib.request.build_opener(
        urllib.request.ProxyHandler(),
        RejectRedirect(),
        HTTP10HTTPSHandler(context=ssl.create_default_context()),
    )


def _header_values(headers, name):
    get_all = getattr(headers, "get_all", None)
    if get_all is not None:
        return get_all(name, []) or []
    value = headers.get(name)
    return [] if value is None else [value]


def fetch_map(token):
    request = urllib.request.Request(
        ENDPOINT,
        headers={
            "Authorization": "Bearer " + token,
            "Accept": "application/json",
            "Accept-Encoding": "identity",
            "Cache-Control": "no-cache",
        },
        method="GET",
    )
    try:
        response = _opener().open(request, timeout=15)
    except urllib.error.HTTPError as error:
        raise RuntimeError("HTTP status %d" % error.code) from None
    except Exception as error:
        detail = " ".join(str(error).split())
        if token:
            detail = detail.replace(token, "[hidden]")
        detail = detail[:160]
        suffix = ": " + detail if detail else ""
        raise RuntimeError("HTTPS request failed (%s%s)" % (type(error).__name__, suffix)) from None

    with response:
        if response.getcode() != 200:
            raise RuntimeError("HTTP status %d" % response.getcode())
        if response.geturl() != ENDPOINT:
            raise RuntimeError("response endpoint changed")
        encodings = _header_values(response.headers, "Content-Encoding")
        if len(encodings) > 1 or any(value.strip().lower() not in ("", "identity") for value in encodings):
            raise RuntimeError("compressed response rejected")
        transfers = _header_values(response.headers, "Transfer-Encoding")
        if transfers:
            transfer = ", ".join(value.strip() for value in transfers)
            raise RuntimeError("transfer-encoded response rejected (%s)" % transfer[:80])
        ages = _header_values(response.headers, "Age")
        if len(ages) > 1:
            raise RuntimeError("duplicate Age header rejected")
        age = ages[0] if ages else None
        if age is not None and (not age.strip() or any(char != "0" for char in age.strip())):
            raise RuntimeError("cached response rejected")
        lengths = _header_values(response.headers, "Content-Length")
        if len(lengths) > 1:
            raise RuntimeError("duplicate Content-Length rejected")
        if lengths:
            length_text = lengths[0].strip()
            if not length_text or not length_text.isdigit():
                raise RuntimeError("invalid Content-Length")
            length = int(length_text)
            if length <= 0 or length > MAX_BODY:
                raise RuntimeError("response length outside the allowed limit")
            framing = "content-length"
        else:
            if not getattr(response, "will_close", False):
                raise RuntimeError("response without Content-Length is not close-delimited")
            length = None
            framing = "close-delimited"
        try:
            body = response.read(MAX_BODY + 1)
        except Exception as error:
            raise RuntimeError("response body read failed (%s)" % type(error).__name__) from None
        if len(body) <= 0 or len(body) > MAX_BODY or (length is not None and len(body) != length):
            raise RuntimeError("incomplete or oversized response")
        return body, len(body), age, framing


def decode_with_firmware(body):
    cxx = os.environ.get("CXX", "c++")
    with tempfile.TemporaryDirectory(prefix="geekdesk-alerts-in-ua-") as directory:
        binary = str(Path(directory) / "alerts-in-ua-probe")
        result = subprocess.run(
            [cxx, "-std=c++11", "-Wall", "-Wextra", "-Werror", "-pedantic",
             "-I" + str(ROOT / "include"), str(ROOT / "tests" / "alerts_in_ua_live_probe.cpp"),
             "-o", binary],
            stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, check=False,
        )
        if result.returncode:
            raise RuntimeError("host firmware-decoder probe failed to compile")
        result = subprocess.run([binary], input=body, stdout=subprocess.PIPE, stderr=subprocess.PIPE, check=False)
        if result.returncode:
            raise RuntimeError("firmware decoder rejected the live response")
        return result.stdout.decode("utf-8", "strict").strip()


def main():
    token = getpass.getpass("Alerts.in.ua API token (input hidden): ").strip()
    if not token or any(ord(char) < 33 or ord(char) > 126 for char in token):
        print("Помилка: токен порожній або має неприпустимі символи.", file=sys.stderr)
        return 2
    try:
        body, size, age, framing = fetch_map(token)
        result = decode_with_firmware(body)
    except RuntimeError as error:
        print("Помилка live-перевірки: " + str(error), file=sys.stderr)
        return 1
    finally:
        token = None

    print("Alerts.in.ua HTTPS GET: TLS verification enabled; no redirects; Bearer Authorization header.")
    print("Статус: HTTP 200; тіло %d байт; Age: %s." % (size, "відсутній" if age is None else age.strip()))
    print("Фреймування: %s." % framing)
    print(result)
    return 0


if __name__ == "__main__":
    sys.exit(main())
