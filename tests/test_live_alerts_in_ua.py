"""Exercise the Alerts.in.ua read-only probe without network requests."""

import importlib.util
import unittest
from email.message import Message
from pathlib import Path
from unittest.mock import patch


SCRIPT = Path(__file__).resolve().parents[1] / "tools" / "test_live_alerts_in_ua.py"
SPEC = importlib.util.spec_from_file_location("live_alerts_in_ua_probe", SCRIPT)
LIVE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(LIVE)


class FakeResponse:
    def __init__(self, body, headers=None, status=200, url=None, will_close=False):
        self.body = body
        self.headers = headers or {}
        self.status = status
        self.url = url or LIVE.ENDPOINT
        self.will_close = will_close

    def __enter__(self):
        return self

    def __exit__(self, *_args):
        return False

    def getcode(self):
        return self.status

    def geturl(self):
        return self.url

    def read(self, _limit):
        return self.body


class FakeOpener:
    def __init__(self, response):
        self.response = response
        self.request = None
        self.timeout = None

    def open(self, request, timeout):
        self.request = request
        self.timeout = timeout
        return self.response


class FailedOpener:
    def open(self, request, timeout):
        del timeout
        raise ValueError("failed request with " + request.get_header("Authorization"))


class AlertsInUaProbeTests(unittest.TestCase):
    def fetch(self, response):
        opener = FakeOpener(response)
        with patch.object(LIVE, "_opener", return_value=opener):
            result = LIVE.fetch_map("synthetic-fixture-token")
        return result, opener

    def test_accepts_fresh_response_with_bearer_authorization(self):
        body = b"NNNNNNNNNNNNRNNNNNNNNNNNNNN"
        result, opener = self.fetch(FakeResponse(body, {"Content-Length": str(len(body)), "Age": "0"}))
        self.assertEqual(result, (body, len(body), "0", "content-length"))
        self.assertEqual(opener.request.full_url, LIVE.ENDPOINT)
        self.assertEqual(opener.request.get_method(), "GET")
        self.assertEqual(opener.request.get_header("Authorization"), "Bearer synthetic-fixture-token")
        self.assertEqual(opener.timeout, 15)

    def test_probe_uses_http10_like_firmware(self):
        self.assertEqual(LIVE.HTTP10HTTPSConnection._http_vsn, 10)
        self.assertEqual(LIVE.HTTP10HTTPSConnection._http_vsn_str, "HTTP/1.0")
        handler = LIVE.HTTP10HTTPSHandler(context=LIVE.ssl.create_default_context())
        request = LIVE.urllib.request.Request(LIVE.ENDPOINT)
        sentinel = object()
        with patch.object(handler, "do_open", return_value=sentinel) as do_open:
            self.assertIs(handler.https_open(request), sentinel)
        do_open.assert_called_once_with(
            LIVE.HTTP10HTTPSConnection,
            request,
            context=handler._context,
        )

    def test_https_error_detail_redacts_token(self):
        with patch.object(LIVE, "_opener", return_value=FailedOpener()):
            with self.assertRaises(RuntimeError) as raised:
                LIVE.fetch_map("synthetic-fixture-token")
        message = str(raised.exception)
        self.assertIn("ValueError", message)
        self.assertIn("[hidden]", message)
        self.assertNotIn("synthetic-fixture-token", message)

    def test_rejects_non_success_status(self):
        with self.assertRaisesRegex(RuntimeError, "HTTP status 503"):
            self.fetch(FakeResponse(b"N", status=503))

    def test_rejects_changed_response_url(self):
        body = b"N"
        with self.assertRaisesRegex(RuntimeError, "endpoint changed"):
            self.fetch(FakeResponse(body, {"Content-Length": "1"}, url="https://example.invalid/"))

    def test_rejects_compressed_or_transfer_encoded_response(self):
        body = b"N"
        with self.assertRaisesRegex(RuntimeError, "compressed response"):
            self.fetch(FakeResponse(body, {"Content-Length": "1", "Content-Encoding": "gzip"}))
        with self.assertRaisesRegex(RuntimeError, "transfer-encoded"):
            self.fetch(FakeResponse(body, {"Content-Length": "1", "Transfer-Encoding": "chunked"}))

    def test_rejects_nonzero_age(self):
        body = b"N"
        with self.assertRaisesRegex(RuntimeError, "cached response"):
            self.fetch(FakeResponse(body, {"Content-Length": "1", "Age": "1"}))

    def test_rejects_missing_or_oversized_length(self):
        with self.assertRaisesRegex(RuntimeError, "not close-delimited"):
            self.fetch(FakeResponse(b"N"))
        with self.assertRaisesRegex(RuntimeError, "outside the allowed limit"):
            self.fetch(FakeResponse(b"N", {"Content-Length": str(LIVE.MAX_BODY + 1)}))

    def test_accepts_bounded_close_delimited_body(self):
        body = b'"NNNNNNNNNNNNRNNNNNNNNNNNNNN"'
        result, _ = self.fetch(FakeResponse(body, will_close=True))
        self.assertEqual(result, (body, len(body), None, "close-delimited"))

    def test_rejects_oversized_close_delimited_body(self):
        with self.assertRaisesRegex(RuntimeError, "incomplete or oversized"):
            self.fetch(FakeResponse(b"N" * (LIVE.MAX_BODY + 1), will_close=True))

    def test_rejects_duplicate_content_length(self):
        headers = Message()
        headers.add_header("Content-Length", "1")
        headers.add_header("Content-Length", "1")
        with self.assertRaisesRegex(RuntimeError, "duplicate Content-Length"):
            self.fetch(FakeResponse(b"N", headers))

    def test_rejects_truncated_body(self):
        with self.assertRaisesRegex(RuntimeError, "incomplete or oversized"):
            self.fetch(FakeResponse(b"N", {"Content-Length": "2"}))


if __name__ == "__main__":
    unittest.main(verbosity=2)
