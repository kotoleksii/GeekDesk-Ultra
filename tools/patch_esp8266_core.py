#!/usr/bin/env python3
"""Patch bounded TLS deadlines and wipe HTTP authorization header copies."""
from pathlib import Path
import os
import sys

project_root = Path(__file__).resolve().parents[1]
core = Path(os.environ.get("PLATFORMIO_CORE_DIR", project_root / ".pio" / "platformio-core"))
wifi = core / "packages/framework-arduinoespressif8266/libraries/ESP8266WiFi/src"
header = wifi / "WiFiClientSecureBearSSL.h"
source = wifi / "WiFiClientSecureBearSSL.cpp"
server_header = wifi / "WiFiServerSecureBearSSL.h"
server_source = wifi / "WiFiServerSecureBearSSL.cpp"
http_client_source = core / "packages/framework-arduinoespressif8266/libraries/ESP8266HTTPClient/src/ESP8266HTTPClient.cpp"
postmortem_source = core / "packages/framework-arduinoespressif8266/cores/esp8266/core_esp8266_postmortem.cpp"
for path in (header, source, server_header, server_source, http_client_source, postmortem_source):
    if not path.is_file():
        sys.exit(f"BLOCKED: ESP8266 Arduino Core source not found: {path}")


def write_text_if_changed(path, text):
    if path.read_text() != text:
        path.write_text(text)


def replace_block(text, start, end, replacement, marker, label):
    start_at = text.find(start)
    end_at = text.find(end, start_at + len(start)) if start_at >= 0 else -1
    if start_at < 0 or end_at < 0:
        sys.exit(f"BLOCKED: unsupported ESP8266 {label} API")
    block = text[start_at:end_at]
    if marker in block:
        return text
    return text[:start_at] + replacement + text[end_at:]


h = header.read_text()
ctx_start = h.find("class WiFiClientSecureCtx : public WiFiClient")
ctx_end = h.find("}; // class WiFiClientSecureCtx", ctx_start)
if ctx_start < 0 or ctx_end < 0:
    sys.exit("BLOCKED: unsupported ESP8266 BearSSL context declaration")
old_api = "    void setSecureTimeout(uint32_t timeout) { _timeout = timeout; } // GeekDesk bounded TLS wait"
new_api = "    void setSecureTimeout(uint32_t timeout) { _secureTimeout = timeout; } // GeekDesk absolute TLS deadline"
ctx_block = h[ctx_start:ctx_end]
if old_api in ctx_block:
    h = h.replace(old_api, new_api, 1)
elif new_api not in ctx_block:
    anchor = "    void setSession(Session *session) { _session = session; }"
    if anchor not in ctx_block:
        sys.exit("BLOCKED: unsupported ESP8266 BearSSL session API")
    h = h.replace(anchor, anchor + "\n" + new_api, 1)
ctx_end = h.find("}; // class WiFiClientSecureCtx", ctx_start)
ctx_set_timeout = "    void setTimeout(unsigned long timeout); // GeekDesk forwards stream timeout to the TCP socket"
if ctx_set_timeout not in h[ctx_start:ctx_end]:
    h = h.replace(new_api, new_api + "\n" + ctx_set_timeout, 1)
ctx_end = h.find("}; // class WiFiClientSecureCtx", ctx_start)
ctx_request_timeout = "    void setRequestTimeout(uint32_t timeout); // GeekDesk total HTTP transaction deadline\n    void clearRequestTimeout();"
if ctx_request_timeout not in h[ctx_start:ctx_end]:
    if ctx_set_timeout not in h[ctx_start:ctx_end]:
        sys.exit("BLOCKED: unsupported ESP8266 secure request timeout API")
    h = h.replace(ctx_set_timeout, ctx_set_timeout + "\n" + ctx_request_timeout, 1)
if "    uint32_t _secureTimeout;" not in h[ctx_start:ctx_end]:
    anchor = "    uint32_t _tls_max;"
    pos = h.find(anchor, ctx_start, ctx_end)
    if pos < 0:
        sys.exit("BLOCKED: unsupported ESP8266 BearSSL context fields")
    end = pos + len(anchor)
    fields = "\n    uint32_t _secureTimeout;\n    uint32_t _secureDeadline;\n    bool _secureDeadlineActive;"
    h = h[:end] + fields + h[end:]
ctx_end = h.find("}; // class WiFiClientSecureCtx", ctx_start)
ctx_request_fields = "    uint32_t _requestDeadline;\n    bool _requestDeadlineActive;"
if ctx_request_fields not in h[ctx_start:ctx_end]:
    anchor = "    bool _secureDeadlineActive;"
    if anchor not in h[ctx_start:ctx_end]:
        sys.exit("BLOCKED: unsupported ESP8266 secure request deadline fields")
    h = h.replace(anchor, anchor + "\n" + ctx_request_fields, 1)

# Report where a connection attempt spent its time without exposing session data.
stats_type = """// GeekDesk connection timings; no keys, session IDs or host data.
struct HandshakeStats {
    uint32_t dnsMs = 0;
    uint32_t tcpMs = 0;
    uint32_t tlsMs = 0;
    uint32_t maxStepMs = 0; // longest single BearSSL receive step, which cannot be interrupted
    bool resumed = false;
};

"""
if "struct HandshakeStats {" not in h:
    h = h.replace("class WiFiClientSecureCtx : public WiFiClient {", stats_type + "class WiFiClientSecureCtx : public WiFiClient {", 1)
ctx_start = h.find("class WiFiClientSecureCtx : public WiFiClient")
ctx_end = h.find("}; // class WiFiClientSecureCtx", ctx_start)
ctx_stats_api = "    const HandshakeStats& handshakeStats() const { return _handshakeStats; }"
if ctx_stats_api not in h[ctx_start:ctx_end]:
    h = h.replace(ctx_request_timeout, ctx_request_timeout + "\n" + ctx_stats_api, 1)
ctx_end = h.find("}; // class WiFiClientSecureCtx", ctx_start)
ctx_stats_fields = "    HandshakeStats _handshakeStats;\n    void _dropFailedHandshake();"
if ctx_stats_fields not in h[ctx_start:ctx_end]:
    h = h.replace(ctx_request_fields, ctx_request_fields + "\n" + ctx_stats_fields, 1)

# Pass the configured server handshake budget into the accepted TLS client before
# its constructor performs the handshake.
ctx_ctor_old = """    WiFiClientSecureCtx(ClientContext *client, const X509List *chain, unsigned cert_issuer_key_type,
                      const PrivateKey *sk, int iobuf_in_size, int iobuf_out_size, ServerSessions *cache,
                      const X509List *client_CA_ta, int tls_min, int tls_max);"""
ctx_ctor_new = """    WiFiClientSecureCtx(ClientContext *client, const X509List *chain, unsigned cert_issuer_key_type,
                      const PrivateKey *sk, int iobuf_in_size, int iobuf_out_size, ServerSessions *cache,
                      const X509List *client_CA_ta, int tls_min, int tls_max, uint32_t secureTimeout);"""
if ctx_ctor_old in h:
    h = h.replace(ctx_ctor_old, ctx_ctor_new, 1)
elif ctx_ctor_new not in h:
    sys.exit("BLOCKED: unsupported ESP8266 EC server-client constructor")
ctx_ctor_old = """    WiFiClientSecureCtx(ClientContext* client, const X509List *chain, const PrivateKey *sk,
                      int iobuf_in_size, int iobuf_out_size, ServerSessions *cache,
                      const X509List *client_CA_ta, int tls_min, int tls_max);"""
ctx_ctor_new = """    WiFiClientSecureCtx(ClientContext* client, const X509List *chain, const PrivateKey *sk,
                      int iobuf_in_size, int iobuf_out_size, ServerSessions *cache,
                      const X509List *client_CA_ta, int tls_min, int tls_max, uint32_t secureTimeout);"""
if ctx_ctor_old in h:
    h = h.replace(ctx_ctor_old, ctx_ctor_new, 1)
elif ctx_ctor_new not in h:
    sys.exit("BLOCKED: unsupported ESP8266 RSA server-client constructor")
wrap_ctor_old = """    WiFiClientSecure(ClientContext *client, const X509List *chain, unsigned cert_issuer_key_type,
                      const PrivateKey *sk, int iobuf_in_size, int iobuf_out_size, ServerSessions *cache,
                      const X509List *client_CA_ta, int tls_min, int tls_max):
      _ctx(new WiFiClientSecureCtx(client, chain, cert_issuer_key_type, sk, iobuf_in_size, iobuf_out_size, cache, client_CA_ta, tls_min, tls_max)) {"""
wrap_ctor_new = """    WiFiClientSecure(ClientContext *client, const X509List *chain, unsigned cert_issuer_key_type,
                      const PrivateKey *sk, int iobuf_in_size, int iobuf_out_size, ServerSessions *cache,
                      const X509List *client_CA_ta, int tls_min, int tls_max, uint32_t secureTimeout):
      _ctx(new WiFiClientSecureCtx(client, chain, cert_issuer_key_type, sk, iobuf_in_size, iobuf_out_size, cache, client_CA_ta, tls_min, tls_max, secureTimeout)) {"""
if wrap_ctor_old in h:
    h = h.replace(wrap_ctor_old, wrap_ctor_new, 1)
elif wrap_ctor_new not in h:
    sys.exit("BLOCKED: unsupported ESP8266 EC wrapper constructor")
wrap_ctor_old = """    WiFiClientSecure(ClientContext* client, const X509List *chain, const PrivateKey *sk,
                      int iobuf_in_size, int iobuf_out_size, ServerSessions *cache,
                      const X509List *client_CA_ta, int tls_min, int tls_max):
      _ctx(new WiFiClientSecureCtx(client, chain, sk, iobuf_in_size, iobuf_out_size, cache, client_CA_ta, tls_min, tls_max)) {"""
wrap_ctor_new = """    WiFiClientSecure(ClientContext* client, const X509List *chain, const PrivateKey *sk,
                      int iobuf_in_size, int iobuf_out_size, ServerSessions *cache,
                      const X509List *client_CA_ta, int tls_min, int tls_max, uint32_t secureTimeout):
      _ctx(new WiFiClientSecureCtx(client, chain, sk, iobuf_in_size, iobuf_out_size, cache, client_CA_ta, tls_min, tls_max, secureTimeout)) {"""
if wrap_ctor_old in h:
    h = h.replace(wrap_ctor_old, wrap_ctor_new, 1)
elif wrap_ctor_new not in h:
    sys.exit("BLOCKED: unsupported ESP8266 RSA wrapper constructor")
secure_wrapper_start = h.find("class WiFiClientSecure : public WiFiClient")
secure_wrapper_end = h.find("private:", secure_wrapper_start)
if secure_wrapper_start < 0 or secure_wrapper_end < 0:
    sys.exit("BLOCKED: unsupported ESP8266 secure wrapper declaration")
wrapper_timeout = "    void setTimeout(unsigned long timeout); // GeekDesk forwards stream timeout to the TLS context"
wrapper_block = h[secure_wrapper_start:secure_wrapper_end]
wrapper_anchor = "    void setSecureTimeout(uint32_t timeout) { _ctx->setSecureTimeout(timeout); }"
if wrapper_timeout not in wrapper_block:
    if wrapper_anchor not in wrapper_block:
        session_anchor = "    void setSession(Session *session) { _ctx->setSession(session); }"
        if session_anchor not in wrapper_block:
            sys.exit("BLOCKED: unsupported ESP8266 secure wrapper session API")
        wrapper_block = wrapper_block.replace(session_anchor, session_anchor + "\n" + wrapper_anchor, 1)
    wrapper_block = wrapper_block.replace(wrapper_anchor, wrapper_anchor + "\n" + wrapper_timeout, 1)
wrapper_request_timeout = "    void setRequestTimeout(uint32_t timeout); // GeekDesk bounds one complete HTTP transaction\n    void clearRequestTimeout();"
if wrapper_request_timeout not in wrapper_block:
    wrapper_timeout_anchor = "    void setTimeout(unsigned long timeout); // GeekDesk forwards stream timeout to the TLS context"
    if wrapper_timeout_anchor not in wrapper_block:
        sys.exit("BLOCKED: unsupported ESP8266 secure request wrapper API")
    wrapper_block = wrapper_block.replace(wrapper_timeout_anchor, wrapper_timeout_anchor + "\n" + wrapper_request_timeout, 1)
wrapper_stats_api = "    const HandshakeStats& handshakeStats() const { return _ctx->handshakeStats(); }"
if wrapper_stats_api not in wrapper_block:
    wrapper_block = wrapper_block.replace(wrapper_request_timeout, wrapper_request_timeout + "\n" + wrapper_stats_api, 1)
h = h[:secure_wrapper_start] + wrapper_block + h[secure_wrapper_end:]
write_text_if_changed(header, h)

s = source.read_text()
old_ctor = """WiFiClientSecureCtx::WiFiClientSecureCtx(ClientContext* client,
                                     const X509List *chain, const PrivateKey *sk,
                                     int iobuf_in_size, int iobuf_out_size, ServerSessions *cache,
                                     const X509List *client_CA_ta, int tls_min, int tls_max) {"""
new_ctor = """WiFiClientSecureCtx::WiFiClientSecureCtx(ClientContext* client,
                                     const X509List *chain, const PrivateKey *sk,
                                     int iobuf_in_size, int iobuf_out_size, ServerSessions *cache,
                                     const X509List *client_CA_ta, int tls_min, int tls_max, uint32_t secureTimeout) {"""
if old_ctor in s:
    s = s.replace(old_ctor, new_ctor, 1)
elif new_ctor not in s:
    sys.exit("BLOCKED: unsupported ESP8266 RSA server-client constructor")
old_ctor = """WiFiClientSecureCtx::WiFiClientSecureCtx(ClientContext *client,
                                     const X509List *chain,
                                     unsigned cert_issuer_key_type, const PrivateKey *sk,
                                     int iobuf_in_size, int iobuf_out_size, ServerSessions *cache,
                                     const X509List *client_CA_ta, int tls_min, int tls_max) {"""
new_ctor = """WiFiClientSecureCtx::WiFiClientSecureCtx(ClientContext *client,
                                     const X509List *chain,
                                     unsigned cert_issuer_key_type, const PrivateKey *sk,
                                     int iobuf_in_size, int iobuf_out_size, ServerSessions *cache,
                                     const X509List *client_CA_ta, int tls_min, int tls_max, uint32_t secureTimeout) {"""
if old_ctor in s:
    s = s.replace(old_ctor, new_ctor, 1)
elif new_ctor not in s:
    sys.exit("BLOCKED: unsupported ESP8266 EC server-client constructor")
for ctor_marker in (
    "WiFiClientSecureCtx::WiFiClientSecureCtx(ClientContext* client,",
    "WiFiClientSecureCtx::WiFiClientSecureCtx(ClientContext *client,",
):
    ctor_start = s.find(ctor_marker)
    ctor_end = s.find("\n}", ctor_start) if ctor_start >= 0 else -1
    if ctor_start < 0 or ctor_end < 0:
        sys.exit("BLOCKED: unsupported ESP8266 secure server-client constructor")
    ctor = s[ctor_start:ctor_end]
    if "_secureTimeout = secureTimeout;" not in ctor:
        clear = "  _clear();"
        if clear not in ctor:
            sys.exit("BLOCKED: unsupported ESP8266 secure server-client initialization")
        ctor = ctor.replace(clear, clear + "\n  _secureTimeout = secureTimeout;", 1)
        s = s[:ctor_start] + ctor + s[ctor_end:]

timeout_implementation = """void WiFiClientSecureCtx::setTimeout(unsigned long timeout) {
  Stream::setTimeout(timeout);
  if (_client) _client->setTimeout(timeout);
}

void WiFiClientSecure::setTimeout(unsigned long timeout) {
  Stream::setTimeout(timeout);
  _ctx->setTimeout(timeout);
}
"""
request_timeout_implementation = """void WiFiClientSecureCtx::setRequestTimeout(uint32_t timeout) {
  _requestDeadline = millis() + timeout;
  _requestDeadlineActive = true;
}

void WiFiClientSecureCtx::clearRequestTimeout() {
  _requestDeadlineActive = false;
}

void WiFiClientSecure::setRequestTimeout(uint32_t timeout) {
  _ctx->setRequestTimeout(timeout);
}

void WiFiClientSecure::clearRequestTimeout() {
  _ctx->clearRequestTimeout();
}
"""
if "void WiFiClientSecure::setTimeout(unsigned long timeout)" not in s:
    anchor = "namespace BearSSL {\n"
    if anchor not in s:
        sys.exit("BLOCKED: unsupported ESP8266 secure timeout implementation point")
    s = s.replace(anchor, anchor + "\n" + timeout_implementation, 1)
if "void WiFiClientSecureCtx::setRequestTimeout(uint32_t timeout)" not in s:
    anchor = "namespace BearSSL {\n"
    if anchor not in s:
        sys.exit("BLOCKED: unsupported ESP8266 request timeout implementation point")
    s = s.replace(anchor, anchor + "\n" + request_timeout_implementation, 1)

drop_implementation = """void WiFiClientSecureCtx::_dropFailedHandshake() {
  // HTTPClient probes available() after a failed connect; buffered records would
  // otherwise resume this handshake and block again. Reset TCP without a TLS flush.
  // The engine is kept until stop() so getLastSSLError() still reports the cause.
  if (!_client) return;
  _client->discard_received();
  _client->abort();
}
"""
if "void WiFiClientSecureCtx::_dropFailedHandshake()" not in s:
    anchor = "namespace BearSSL {\n"
    s = s.replace(anchor, anchor + "\n" + drop_implementation, 1)

s = replace_block(
    s,
    "void WiFiClientSecureCtx::_clear() {",
    "\nvoid WiFiClientSecureCtx::_clearAuthenticationSettings() {",
    """void WiFiClientSecureCtx::_clear() {
  // Keep stream I/O and full TLS connection deadlines independent.
  _timeout = 15000;
  _secureTimeout = 15000;
  _secureDeadline = 0;
  _secureDeadlineActive = false;
  _requestDeadline = 0;
  _requestDeadlineActive = false;

  _sc = nullptr;
  _sc_svr = nullptr;
  _eng = nullptr;
  _x509_minimal = nullptr;
  _x509_insecure = nullptr;
  _x509_knownkey = nullptr;
  _iobuf_in = nullptr;
  _iobuf_out = nullptr;
  _now = 0; // You can override or ensure time() is correct w/configTime
  _ta = nullptr;
  setBufferSizes(16384, 512); // Minimum safe
  _handshake_done = false;
  _recvapp_buf = nullptr;
  _recvapp_len = 0;
  _oom_err = false;
  _session = nullptr;
  _cipher_list = nullptr;
  _cipher_cnt = 0;
  _tls_min = BR_TLS10;
  _tls_max = BR_TLS12;
}
""",
    "_requestDeadlineActive = false;",
    "context clear",
)
s = replace_block(
    s,
    "int WiFiClientSecureCtx::connect(IPAddress ip, uint16_t port) {",
    "\nint WiFiClientSecureCtx::connect(const char* name, uint16_t port) {",
    """int WiFiClientSecureCtx::connect(IPAddress ip, uint16_t port) {
  const uint32_t started = millis();
  _handshakeStats = HandshakeStats();
  const uint32_t streamTimeout = _timeout;
  uint32_t budget = _secureTimeout ? _secureTimeout : 1;
  if (_requestDeadlineActive) {
    const int32_t requestRemaining = int32_t(_requestDeadline - started);
    if (requestRemaining <= 0) return 0;
    if (budget > uint32_t(requestRemaining)) budget = uint32_t(requestRemaining);
  }
  _secureDeadline = started + budget;
  _secureDeadlineActive = true;
  _timeout = budget;
  const int tcpConnected = WiFiClient::connect(ip, port);
  _handshakeStats.tcpMs = millis() - started;
  if (!tcpConnected) {
    _secureDeadlineActive = false;
    _timeout = streamTimeout;
    return 0;
  }
  const uint32_t elapsed = millis() - started;
  if (elapsed >= budget) {
    WiFiClient::stop();
    _secureDeadlineActive = false;
    _timeout = streamTimeout;
    if (_client) _client->setTimeout(streamTimeout);
    return 0;
  }
  _timeout = budget - elapsed;
  if (_client) _client->setTimeout(_timeout);
  const int result = _connectSSL(nullptr);
  _handshakeStats.tlsMs = millis() - started - elapsed;
  if (!result) _dropFailedHandshake();
  _secureDeadlineActive = false;
  _timeout = streamTimeout;
  if (_client) _client->setTimeout(streamTimeout);
  return result;
}
""",
    "if (!result) _dropFailedHandshake();",
    "IP address TLS connect",
)
s = replace_block(
    s,
    "int WiFiClientSecureCtx::connect(const char* name, uint16_t port) {",
    "\nint WiFiClientSecureCtx::connect(const String& host, uint16_t port) {",
    """int WiFiClientSecureCtx::connect(const char* name, uint16_t port) {
  const uint32_t started = millis();
  _handshakeStats = HandshakeStats();
  const uint32_t streamTimeout = _timeout;
  uint32_t budget = _secureTimeout ? _secureTimeout : 1;
  if (_requestDeadlineActive) {
    const int32_t requestRemaining = int32_t(_requestDeadline - started);
    if (requestRemaining <= 0) return 0;
    if (budget > uint32_t(requestRemaining)) budget = uint32_t(requestRemaining);
  }
  _secureDeadline = started + budget;
  _secureDeadlineActive = true;
  IPAddress remote_addr;
  const int resolved = WiFi.hostByName(name, remote_addr, budget);
  _handshakeStats.dnsMs = millis() - started;
  if (!resolved) {
    _secureDeadlineActive = false;
    _timeout = streamTimeout;
    DEBUG_BSSL("connect: Name lookup failure\\n");
    return 0;
  }
  uint32_t elapsed = millis() - started;
  if (elapsed >= budget) {
    _secureDeadlineActive = false;
    _timeout = streamTimeout;
    return 0;
  }
  _timeout = budget - elapsed;
  const uint32_t tcpStarted = millis();
  const int tcpConnected = WiFiClient::connect(remote_addr, port);
  const uint32_t tcpDone = millis();
  _handshakeStats.tcpMs = tcpDone - tcpStarted;
  if (!tcpConnected) {
    _secureDeadlineActive = false;
    _timeout = streamTimeout;
    DEBUG_BSSL("connect: Unable to connect TCP socket\\n");
    return 0;
  }
  elapsed = millis() - started;
  if (elapsed >= budget) {
    WiFiClient::stop();
    _secureDeadlineActive = false;
    _timeout = streamTimeout;
    if (_client) _client->setTimeout(streamTimeout);
    return 0;
  }
  _timeout = budget - elapsed;
  if (_client) _client->setTimeout(_timeout);
  const int result = _connectSSL(name);
  _handshakeStats.tlsMs = millis() - tcpDone;
  if (!result) _dropFailedHandshake();
  _secureDeadlineActive = false;
  _timeout = streamTimeout;
  if (_client) _client->setTimeout(streamTimeout);
  return result;
}
""",
    "if (!result) _dropFailedHandshake();",
    "hostname TLS connect",
)
run_start = s.find("int WiFiClientSecureCtx::_run_until(unsigned target, bool blocking) {")
run_end = s.find("\nbool WiFiClientSecureCtx::_wait_for_handshake() {", run_start)
if run_start < 0 or run_end < 0:
    sys.exit("BLOCKED: unsupported ESP8266 TLS engine wait")
run = s[run_start:run_end]
old_timeout = "  esp8266::polledTimeout::oneShotMs loopTimeout(_timeout);"
new_timeout = """  uint32_t runTimeout = _timeout;
  if (_secureDeadlineActive) {
    const int32_t remaining = int32_t(_secureDeadline - millis());
    if (remaining <= 0) return -1;
    if (runTimeout > uint32_t(remaining)) runTimeout = uint32_t(remaining);
  }
  if (_requestDeadlineActive) {
    const int32_t remaining = int32_t(_requestDeadline - millis());
    if (remaining <= 0) return -1;
    if (runTimeout > uint32_t(remaining)) runTimeout = uint32_t(remaining);
  }
  struct TimeoutScope {
    unsigned long& target;
    unsigned long previous;
    TimeoutScope(unsigned long& value, unsigned long temporary) : target(value), previous(value) { target = temporary; }
    ~TimeoutScope() { target = previous; }
  } timeoutScope(_timeout, runTimeout);
  esp8266::polledTimeout::oneShotMs loopTimeout(runTimeout);"""
if old_timeout in run:
    run = run.replace(old_timeout, new_timeout, 1)
elif "uint32_t runTimeout = _timeout;" not in run:
    sys.exit("BLOCKED: unsupported ESP8266 TLS engine timeout")
request_run_timeout = """  if (_requestDeadlineActive) {
    const int32_t remaining = int32_t(_requestDeadline - millis());
    if (remaining <= 0) return -1;
    if (runTimeout > uint32_t(remaining)) runTimeout = uint32_t(remaining);
  }"""
if request_run_timeout not in run:
    timeout_scope_anchor = "  struct TimeoutScope {"
    if timeout_scope_anchor not in run:
        sys.exit("BLOCKED: unsupported ESP8266 request deadline scope")
    run = run.replace(timeout_scope_anchor, request_run_timeout + "\n" + timeout_scope_anchor, 1)
if "struct TimeoutScope" not in run:
    loop_anchor = "  esp8266::polledTimeout::oneShotMs loopTimeout(runTimeout);"
    timeout_scope = """  struct TimeoutScope {
    unsigned long& target;
    unsigned long previous;
    TimeoutScope(unsigned long& value, unsigned long temporary) : target(value), previous(value) { target = temporary; }
    ~TimeoutScope() { target = previous; }
  } timeoutScope(_timeout, runTimeout);
"""
    if loop_anchor not in run:
        sys.exit("BLOCKED: unsupported ESP8266 TLS engine timeout scope")
    run = run.replace(loop_anchor, timeout_scope + loop_anchor, 1)
else:
    run = run.replace("uint32_t& target;", "unsigned long& target;")
    run = run.replace("uint32_t previous;", "unsigned long previous;")
    run = run.replace(
        "TimeoutScope(uint32_t& value, uint32_t temporary)",
        "TimeoutScope(unsigned long& value, unsigned long temporary)",
    )
yield_anchor = "    optimistic_yield(100);"
deadline_check = "    if (_secureDeadlineActive && int32_t(millis() - _secureDeadline) >= 0) return -1;"
if deadline_check not in run:
    if yield_anchor not in run:
        sys.exit("BLOCKED: unsupported ESP8266 TLS engine yield loop")
    run = run.replace(yield_anchor, yield_anchor + "\n\n" + deadline_check, 1)
request_deadline_check = "    if (_requestDeadlineActive && int32_t(millis() - _requestDeadline) >= 0) return -1;"
if request_deadline_check not in run:
    if deadline_check not in run:
        sys.exit("BLOCKED: unsupported ESP8266 HTTP transaction deadline check")
    run = run.replace(deadline_check, deadline_check + "\n" + request_deadline_check, 1)
deadline_socket_timeout = """    if ((_secureDeadlineActive || _requestDeadlineActive) && _client) {
      int32_t remaining = int32_t(_timeout);
      if (remaining <= 0) return -1;
      if (_secureDeadlineActive) {
        const int32_t secureRemaining = int32_t(_secureDeadline - millis());
        if (secureRemaining <= 0) return -1;
        if (remaining > secureRemaining) remaining = secureRemaining;
      }
      if (_requestDeadlineActive) {
        const int32_t requestRemaining = int32_t(_requestDeadline - millis());
        if (requestRemaining <= 0) return -1;
        if (remaining > requestRemaining) remaining = requestRemaining;
      }
      _client->setTimeout(uint32_t(remaining));
    }"""
old_deadline_socket_timeout = """    if (_secureDeadlineActive && _client) {
      const int32_t remaining = int32_t(_secureDeadline - millis());
      if (remaining <= 0) return -1;
      _client->setTimeout(uint32_t(remaining));
    }"""
previous_deadline_socket_timeout = """    if ((_secureDeadlineActive || _requestDeadlineActive) && _client) {
      int32_t remaining = 0x7fffffff;
      if (_secureDeadlineActive) {
        const int32_t secureRemaining = int32_t(_secureDeadline - millis());
        if (secureRemaining <= 0) return -1;
        if (remaining > secureRemaining) remaining = secureRemaining;
      }
      if (_requestDeadlineActive) {
        const int32_t requestRemaining = int32_t(_requestDeadline - millis());
        if (requestRemaining <= 0) return -1;
        if (remaining > requestRemaining) remaining = requestRemaining;
      }
      _client->setTimeout(uint32_t(remaining));
    }"""
if old_deadline_socket_timeout in run:
    run = run.replace(old_deadline_socket_timeout, deadline_socket_timeout, 1)
elif previous_deadline_socket_timeout in run:
    run = run.replace(previous_deadline_socket_timeout, deadline_socket_timeout, 1)
elif deadline_socket_timeout not in run:
    if request_deadline_check not in run:
        sys.exit("BLOCKED: unsupported ESP8266 TLS socket timeout insertion")
    run = run.replace(request_deadline_check, request_deadline_check + "\n" + deadline_socket_timeout, 1)
old_step = "          br_ssl_engine_recvrec_ack(_eng, rlen);"
new_step = """          const uint32_t stepStarted = millis();
          br_ssl_engine_recvrec_ack(_eng, rlen);
          const uint32_t stepMs = millis() - stepStarted;
          if (stepMs > _handshakeStats.maxStepMs) _handshakeStats.maxStepMs = stepMs;"""
if new_step not in run:
    if old_step not in run:
        sys.exit("BLOCKED: unsupported ESP8266 TLS receive step")
    run = run.replace(old_step, new_step, 1)
s = s[:run_start] + run + s[run_end:]
s = replace_block(
    s,
    "bool WiFiClientSecureCtx::_wait_for_handshake() {",
    "\nstatic uint8_t htoi",
    """bool WiFiClientSecureCtx::_wait_for_handshake() {
  const bool ownsDeadline = !_secureDeadlineActive;
  if (ownsDeadline) {
    const uint32_t budget = _secureTimeout ? _secureTimeout : 1;
    _secureDeadline = millis() + budget;
    _secureDeadlineActive = true;
  }
  _handshake_done = false;
  while (!_handshake_done && _clientConnected()) {
    if (int32_t(millis() - _secureDeadline) >= 0) break;
    const int ret = _run_until(BR_SSL_SENDAPP);
    if (ret < 0) {
      DEBUG_BSSL("_wait_for_handshake: failed or timed out\\n");
      break;
    }
    if (br_ssl_engine_current_state(_eng) & BR_SSL_SENDAPP) {
      _handshake_done = true;
    }
    optimistic_yield(1000);
  }
  const bool result = _handshake_done && int32_t(millis() - _secureDeadline) < 0;
  if (ownsDeadline) _secureDeadlineActive = false;
  return result;
}
""",
    "const bool ownsDeadline = !_secureDeadlineActive;",
    "TLS handshake wait",
)

# Preserve the configured stream timeout across Core's internal _freeSSL reset.
old_connect_reset = '  DEBUG_BSSL("_connectSSL: start connection\\n");\n  _freeSSL();'
new_connect_reset = '  DEBUG_BSSL("_connectSSL: start connection\\n");\n  const uint32_t streamTimeout = _timeout;\n  _freeSSL();\n  _timeout = streamTimeout;'
if old_connect_reset in s:
    s = s.replace(old_connect_reset, new_connect_reset, 1)
elif new_connect_reset not in s:
    sys.exit("BLOCKED: unsupported ESP8266 client TLS reset")

# A resumed TLS 1.2 session echoes the offered session ID.
old_wait = "  auto ret = _wait_for_handshake();"
new_wait = """  auto ret = _wait_for_handshake();
  if (ret && _session) {
    const br_ssl_session_parameters *offered = _session->getSession();
    _handshakeStats.resumed = offered->session_id_len && offered->session_id_len == _eng->session.session_id_len &&
        !memcmp(offered->session_id, _eng->session.session_id, offered->session_id_len);
  }"""
if new_wait not in s:
    if s.count(old_wait) < 1:
        sys.exit("BLOCKED: unsupported ESP8266 client handshake result")
    client_at = s.find("bool WiFiClientSecureCtx::_connectSSL(const char* hostName) {")
    wait_at = s.find(old_wait, client_at)
    if client_at < 0 or wait_at < 0:
        sys.exit("BLOCKED: unsupported ESP8266 client handshake result")
    s = s[:wait_at] + new_wait + s[wait_at + len(old_wait):]

# Upstream clients and LocalAdmin never run TLS at the same time. One static arena
# for their record buffers keeps heap fragmentation from refusing a connection.
s = replace_block(
    s,
    "std::shared_ptr<unsigned char> WiFiClientSecureCtx::_alloc_iobuf(size_t sz)",
    "\nbool WiFiClientSecureCtx::_connectSSL(const char* hostName) {",
    """std::shared_ptr<unsigned char> WiFiClientSecureCtx::_alloc_iobuf(size_t sz)
{ // GeekDesk shared TLS record arena; falls back to heap if it is already in use
  constexpr size_t arenaSize = 9120; // 8192 + 325 receive and 512 + 85 transmit, 4-byte aligned
  alignas(4) static unsigned char arena[arenaSize];
  static size_t arenaUsed = 0;
  static unsigned arenaUsers = 0;
  const size_t aligned = (sz + 3) & ~size_t(3);
  if (aligned <= arenaSize - arenaUsed) {
    unsigned char *block = arena + arenaUsed;
    arenaUsed += aligned;
    ++arenaUsers;
    return std::shared_ptr<unsigned char>(block, [sz](unsigned char *p) {
      // Record buffers hold decrypted headers and tokens.
      volatile unsigned char *bytes = p;
      for (size_t i = 0; i < sz; ++i) bytes[i] = 0;
      if (!--arenaUsers) arenaUsed = 0;
    });
  }
  return std::shared_ptr<unsigned char>(new (std::nothrow) unsigned char[sz], std::default_delete<unsigned char[]>());
}

// Called by connect() to do the actual SSL setup and handshake.
// Returns if the SSL handshake succeeded.
""",
    "GeekDesk shared TLS record arena",
    "TLS record buffer allocation",
)

# Preserve stream timeouts during accepted server TLS setup as well.
for signature, end_signature, label in (
    ("bool WiFiClientSecureCtx::_connectSSLServerRSA(", "\nbool WiFiClientSecureCtx::_connectSSLServerEC(", "RSA server TLS setup"),
    ("bool WiFiClientSecureCtx::_connectSSLServerEC(", "\nint WiFiClientSecureCtx::getLastSSLError(", "EC server TLS setup"),
):
    start_at = s.find(signature)
    end_at = s.find(end_signature, start_at + len(signature)) if start_at >= 0 else -1
    if start_at < 0 or end_at < 0:
        sys.exit(f"BLOCKED: unsupported ESP8266 {label}")
    block = s[start_at:end_at]
    old_reset = "  _freeSSL();"
    new_reset = "  const uint32_t streamTimeout = _timeout;\n  _freeSSL();\n  _timeout = streamTimeout;"
    if "const uint32_t streamTimeout = _timeout;" not in block:
        if old_reset not in block:
            sys.exit(f"BLOCKED: unsupported ESP8266 {label} reset")
        block = block.replace(old_reset, new_reset, 1)
        s = s[:start_at] + block + s[end_at:]

# Retain the Core's intended post-handshake I/O cap without ever lengthening it.
old = "  if (ret) _timeout = 5000;"
new = "  if (ret && _timeout > 5000) _timeout = 5000;"
if old in s:
    s = s.replace(old, new, 1)
elif new not in s:
    sys.exit("BLOCKED: unsupported ESP8266 post-handshake timeout code")

# HTTPClient checks connected() between response reads. Stop reporting a live
# TLS connection at the absolute request deadline so its idle-read timeout
# cannot extend a transaction beyond the scheduler's reserved window.
connected_start = "uint8_t WiFiClientSecureCtx::connected() {"
connected_end = "\nint WiFiClientSecureCtx::availableForWrite"
old_connected_guard = "  if (_requestDeadlineActive && int32_t(millis() - _requestDeadline) >= 0) return false;"
connected_guard = """  if (_requestDeadlineActive && int32_t(millis() - _requestDeadline) >= 0) {
    stop(1);
    _requestDeadlineActive = false;
    return false;
  }"""
connected_at = s.find(connected_start)
connected_end_at = s.find(connected_end, connected_at + len(connected_start)) if connected_at >= 0 else -1
if connected_at < 0 or connected_end_at < 0:
    sys.exit("BLOCKED: unsupported ESP8266 TLS connected() implementation")
connected_block = s[connected_at:connected_end_at]
if old_connected_guard in connected_block:
    connected_block = connected_block.replace(old_connected_guard, connected_guard, 1)
    s = s[:connected_at] + connected_block + s[connected_end_at:]
elif connected_guard not in connected_block:
    anchor = connected_start + "\n"
    if anchor not in connected_block:
        sys.exit("BLOCKED: unsupported ESP8266 TLS connected() entry")
    connected_block = connected_block.replace(anchor, anchor + connected_guard + "\n", 1)
    s = s[:connected_at] + connected_block + s[connected_end_at:]
write_text_if_changed(source, s)

sh = server_header.read_text()
server_method = "    void setSecureTimeout(uint32_t timeout) { _secureTimeout = timeout; } // GeekDesk accepted-client handshake deadline"
if server_method not in sh:
    anchor = "    void setBufferSizes(int recv, int xmit) {"
    if anchor not in sh:
        sys.exit("BLOCKED: unsupported ESP8266 secure server API")
    sh = sh.replace(anchor, server_method + "\n\n" + anchor, 1)
if "    uint32_t _secureTimeout = 15000;" not in sh:
    anchor = "    uint32_t _tls_max = BR_TLS12;"
    if anchor not in sh:
        sys.exit("BLOCKED: unsupported ESP8266 secure server fields")
    sh = sh.replace(anchor, anchor + "\n    uint32_t _secureTimeout = 15000;", 1)
write_text_if_changed(server_header, sh)

ss = server_source.read_text()
for old, new in (
    (
        "WiFiClientSecure result(_unclaimed, _chain, _sk, _iobuf_in_size, _iobuf_out_size, _cache, _client_CA_ta, _tls_min, _tls_max);",
        "WiFiClientSecure result(_unclaimed, _chain, _sk, _iobuf_in_size, _iobuf_out_size, _cache, _client_CA_ta, _tls_min, _tls_max, _secureTimeout);",
    ),
    (
        "WiFiClientSecure result(_unclaimed, _chain, _cert_issuer_key_type, _sk, _iobuf_in_size, _iobuf_out_size, _cache, _client_CA_ta, _tls_min, _tls_max);",
        "WiFiClientSecure result(_unclaimed, _chain, _cert_issuer_key_type, _sk, _iobuf_in_size, _iobuf_out_size, _cache, _client_CA_ta, _tls_min, _tls_max, _secureTimeout);",
    ),
):
    if old in ss:
        ss = ss.replace(old, new, 1)
    elif new not in ss:
        sys.exit("BLOCKED: unsupported ESP8266 secure server accept path")
write_text_if_changed(server_source, ss)

http = http_client_source.read_text()
wipe_helper = """static void wipeString(String& value)
{
    const unsigned int length = value.length();
    volatile char* bytes = value.begin();
    for (unsigned int i = 0; i < length; ++i) {
        bytes[i] = 0;
    }
    value.clear();
}
"""
if "static void wipeString(String& value)" not in http:
    anchor = "void HTTPClient::clear()"
    if anchor not in http:
        sys.exit("BLOCKED: unsupported ESP8266 HTTPClient clear function")
    http = http.replace(anchor, wipe_helper + "\n" + anchor, 1)

old_clear = """void HTTPClient::clear()
{
    _returnCode = 0;
    _size = -1;
    _headers.clear();
    _location.clear();
    _payload.reset();
}"""
new_clear = """void HTTPClient::clear()
{
    _returnCode = 0;
    _size = -1;
    wipeString(_headers);
    _location.clear();
    _payload.reset();
}"""
if old_clear in http:
    http = http.replace(old_clear, new_clear, 1)
elif new_clear not in http:
    sys.exit("BLOCKED: unsupported ESP8266 HTTPClient header cleanup")

old_add = """        if (first) {
            _headers = headerLine + _headers;
        } else {
            _headers += headerLine;
        }"""
new_add = """        if (first) {
            String combined;
            combined.reserve(headerLine.length() + _headers.length());
            combined += headerLine;
            combined += _headers;
            _headers = combined;
            wipeString(combined);
        } else {
            _headers += headerLine;
        }
        wipeString(headerLine);"""
if old_add in http:
    http = http.replace(old_add, new_add, 1)
elif new_add not in http:
    sys.exit("BLOCKED: unsupported ESP8266 HTTPClient addHeader implementation")

old_send = """    DEBUG_HTTPCLIENT(\"[HTTP-Client] sending request header\\n-----\\n%s-----\\n\", header.c_str());

    // transfer all of it, with timeout
    return StreamConstPtr(header).sendAll(_client.get()) == header.length();"""
new_send = """    DEBUG_HTTPCLIENT(\"[HTTP-Client] sending request header (redacted)\\n\");

    // Transfer all of it, then erase the plaintext copy before String releases its buffer.
    const size_t length = header.length();
    const size_t sent = StreamConstPtr(header).sendAll(_client.get());
    wipeString(header);
    return sent == length;"""
if old_send in http:
    http = http.replace(old_send, new_send, 1)
elif new_send not in http:
    sys.exit("BLOCKED: unsupported ESP8266 HTTPClient request-header send path")
write_text_if_changed(http_client_source, http)

# A raw stack dump can hold tokens, passwords or response data. Keep only words in
# the code address range, which is all the exception decoder needs.
postmortem = postmortem_source.read_text()
old_dump = "            pos, values[0], values[1], values[2], values[3], (looksLikeStackFrame)?'<':' ');"
new_dump = "            pos, codeWord(values[0]), codeWord(values[1]), codeWord(values[2]), codeWord(values[3]), (looksLikeStackFrame)?'<':' ');"
code_word = """// GeekDesk: print only code addresses so a crash log cannot expose secrets.
static uint32_t codeWord(uint32_t value) {
    return (value >= 0x40000000 && value < 0x40300000) ? value : 0;
}

"""
dump_start = "static void print_stack(uint32_t start, uint32_t end) {"
if old_dump in postmortem and dump_start in postmortem:
    postmortem = postmortem.replace(dump_start, code_word + dump_start, 1).replace(old_dump, new_dump, 1)
elif new_dump not in postmortem or code_word not in postmortem:
    sys.exit("BLOCKED: unsupported ESP8266 crash dump code")
write_text_if_changed(postmortem_source, postmortem)

print("Applied bounded DNS/TCP/TLS deadlines, wiped HTTP authorization header copies and redacted crash dumps in ESP8266 Arduino Core 3.1.2.")
