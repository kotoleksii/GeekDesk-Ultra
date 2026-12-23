import pathlib
import unittest


ROOT = pathlib.Path(__file__).resolve().parents[1]


class HostRunnerHeaderClassificationTests(unittest.TestCase):
    def test_native_runner_treats_json_c_as_system_headers(self):
        source = (ROOT / "run-native-tests.sh").read_text(encoding="utf-8")
        self.assertIn('-isystem "$JSON_C_INCLUDEDIR"', source)
        self.assertNotIn('-I "$JSON_C_INCLUDEDIR"', source)
        self.assertIn('if [ "$JSON_C_INCLUDEDIR" = /usr/include ]; then', source)

    def test_ubsan_runner_treats_json_c_as_system_headers(self):
        source = (ROOT / "run-ubsan-tests.sh").read_text(encoding="utf-8")
        self.assertIn('-isystem "$JSON_C_INCLUDEDIR"', source)
        self.assertNotIn('-I "$JSON_C_INCLUDEDIR"', source)
        self.assertIn('if [ "$JSON_C_INCLUDEDIR" = /usr/include ]; then', source)

    def test_local_admin_reports_the_candidate_revision(self):
        source = (ROOT / "include/geekdesk/LocalAdmin.h").read_text(encoding="utf-8")
        self.assertIn('document["firmware"] = "Кандидат Stage 8C.37";', source)


if __name__ == "__main__":
    unittest.main(verbosity=2)
