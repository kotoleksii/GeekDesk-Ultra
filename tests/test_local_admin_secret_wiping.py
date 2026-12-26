import pathlib
import re
import unittest


ROOT = pathlib.Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "include/geekdesk/LocalAdmin.h").read_text(encoding="utf-8")
MAIN_SOURCE = (ROOT / "src/main.cpp").read_text(encoding="utf-8")
PAGE = (ROOT / "web/index.html").read_text(encoding="utf-8")
SENSITIVE = (ROOT / "include/geekdesk/SensitiveBytes.h").read_text(encoding="utf-8")


def method_source(name):
    match = re.search(r"\b(?:bool|void|PostResult)\s+" + re.escape(name) + r"\s*\([^;]*\)\s*\{", SOURCE, re.DOTALL)
    if not match:
        raise AssertionError(f"method {name} not found")
    start = match.end() - 1
    end = SOURCE.index("\n    }", start)
    return SOURCE[start:end]


class LocalAdminMemoryTests(unittest.TestCase):
    def test_pending_connections_are_limited_to_one(self):
        self.assertIn("pendingConnectionLimit = 1;", SOURCE)
        self.assertIn("server_.begin(httpsPort, pendingConnectionLimit);", method_source("begin"))

    def test_low_memory_closes_the_waiting_connection(self):
        handle = method_source("handle")
        low = handle.index("ESP.getFreeHeap() < minimumFreeHeap")
        end = handle.index("loadTlsCredentials()")
        self.assertLess(low, end)
        self.assertIn("waiting.stop(1);", handle[low:end])


class LocalAdminSecurityTests(unittest.TestCase):
    def test_request_header_and_csrf_buffers_are_wiped(self):
        self.assertIn("SensitiveBytes wipeLine(line, sizeof(line));", method_source("readRequest"))
        handle = method_source("handle")
        self.assertIn("SensitiveBytes wipeCsrf(request_.csrf, sizeof(request_.csrf));", handle)
        self.assertIn("SensitiveBytes wipeBody(request_.body, sizeof(request_.body));", handle)

    def test_server_is_passwordless_but_limited_to_local_subnet(self):
        self.assertIn("bool begin()", SOURCE)
        self.assertIn("sameSubnet(client.remoteIP(), WiFi.localIP(), WiFi.subnetMask())", method_source("handle"))
        self.assertIn("(remote[i] & mask[i]) != (local[i] & mask[i])", method_source("sameSubnet"))
        self.assertNotIn("adminPassword", SOURCE + MAIN_SOURCE)
        self.assertNotIn("sessionId_", SOURCE)
        self.assertNotIn("password_", SOURCE)

    def test_settings_posts_require_origin_and_csrf(self):
        self.assertIn("return handlePost(client);", method_source("dispatch"))
        post = method_source("handlePost")
        self.assertIn("sameOrigin()", post)
        self.assertLess(post.index("sameOrigin()"), post.index("applyPost()"))
        apply = method_source("applyPost")
        self.assertIn("if (!csrf())", apply)
        self.assertIn('"/api/settings"', apply)
        self.assertLess(apply.index("if (!csrf())"), apply.index("saveSettings("))
        self.assertIn('document["csrf"] = csrfToken_;', method_source("sendSettings"))

    def test_response_buffers_are_wiped(self):
        self.assertIn("SensitiveBytes wipeOutput(output, sizeof(output));", method_source("headers"))
        self.assertIn("~JsonChunks() { SensitiveBytes wipe(buffer_, sizeof(buffer_)); }", SOURCE)
        self.assertIn("ResetSensitiveObject<StaticJsonDocument<512>> wipeDocument(document);", method_source("sendSettings"))
        self.assertIn("ResetSensitiveObject<PostDocument> wipeDocument(document);", method_source("applyPost"))
        self.assertIn("SensitiveBytes wipe(&object_, sizeof(object_));", SENSITIVE)
        self.assertIn("::new (static_cast<void*>(&object_)) T();", SENSITIVE)

    def test_large_response_buffers_do_not_share_a_stack_frame(self):
        self.assertNotIn("StaticJsonDocument", method_source("dispatch"))
        self.assertNotIn("char body[localAdminJsonBodyCapacity]", SOURCE)
        for name in ("sendJsonBody", "headers", "sendStatus", "sendSettings", "handlePost", "applyPost"):
            self.assertRegex(SOURCE, r"__attribute__\(\(noinline\)\) (?:void|bool|PostResult) " + name + r"\(")

    def test_admin_page_has_no_password_login_or_logout(self):
        self.assertNotIn("loginForm", PAGE)
        self.assertNotIn("type=\"password\"", PAGE)
        self.assertNotIn("id=\"logout\"", PAGE)
        self.assertIn("без пароля", PAGE)
        self.assertIn("loadSettings();", PAGE)

    def test_authorization_string_value_is_wiped(self):
        self.assertIn("SensitiveBytes wipeValue(value.begin(),value.length()+1);", MAIN_SOURCE)
        self.assertNotIn("char authorization[", MAIN_SOURCE)

    def test_tls_credentials_are_released_when_idle_and_after_each_request(self):
        begin = method_source("begin")
        handle = method_source("handle")
        release = method_source("releaseTlsCredentials")
        self.assertIn("if (!validateTlsFiles()) return false;", begin)
        self.assertNotIn("loadTlsCredentials()", begin)
        self.assertNotIn("setServerCertificate();", begin)
        self.assertIn("server_.setRSACert(nullptr, nullptr);", release)
        self.assertIn("delete chain_; chain_ = nullptr;", release)
        self.assertIn("delete key_; key_ = nullptr;", release)
        self.assertLess(handle.index("!server_.hasClient()"), handle.index("loadTlsCredentials()"))
        self.assertLess(handle.index("setServerCertificate();"), handle.index("CredentialLease credentials(*this);"))

    def test_idle_startup_checks_file_metadata_without_parsing_credentials(self):
        validate = method_source("validateTlsFiles")
        self.assertIn('LittleFS.open("/admin.crt.pem", "r")', validate)
        self.assertIn('LittleFS.open("/admin.key.pem", "r")', validate)
        self.assertIn("certificateSize > 4096 || privateKeySize > 4096", validate)
        self.assertNotIn("BearSSL::X509List", validate)
        self.assertNotIn("BearSSL::PrivateKey", validate)

    def test_tls_credentials_lease_covers_early_returns_after_accept(self):
        handle = method_source("handle")
        self.assertIn("CredentialLease credentials(*this);", handle)
        self.assertIn("BearSSL::WiFiClientSecure client = server_.accept();", handle)
        self.assertLess(handle.index("CredentialLease credentials(*this);"), handle.index("BearSSL::WiFiClientSecure client = server_.accept();"))

    def test_admin_yields_between_tls_operations(self):
        handle = method_source("handle")
        self.assertIn("server_.setSecureTimeout(handshakeBudget);", handle)
        self.assertLess(handle.index("foreground_ && !foreground_()"), handle.index("dispatch(client);"))
        self.assertIn("checkpoint()", method_source("readLine"))
        self.assertIn("checkpoint()", method_source("readRequest"))
        self.assertIn("checkpoint()", method_source("sendStatic"))
        self.assertNotIn("checkpoint()", method_source("writeAll"))


if __name__ == "__main__":
    unittest.main(verbosity=2)
