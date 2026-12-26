import pathlib
import re
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
ADMIN = (ROOT / "include/geekdesk/LocalAdmin.h").read_text(encoding="utf-8")
PARSER = (ROOT / "include/geekdesk/LocalAdminSettings.h").read_text(encoding="utf-8")
PAYLOAD = (ROOT / "include/geekdesk/LocalAdminStatusPayload.h").read_text(encoding="utf-8")
PAGE = (ROOT / "web/index.html").read_text(encoding="utf-8")


def parse_settings_keys():
    start = PARSER.index("bool parse(")
    return set(re.findall(r'object\["(\w+)"\]', PARSER[start:]))


def page_fields():
    return re.search(r"const fields=\[(.*?)\];", PAGE).group(1).replace("'", "").split(",")


class AdminPageContractTests(unittest.TestCase):
    def test_page_posts_exactly_the_fields_the_firmware_parses(self):
        self.assertEqual(set(page_fields()), parse_settings_keys())
        self.assertEqual(len(page_fields()), len(set(page_fields())))

    def test_field_counts_match_the_shape_check(self):
        required = int(re.search(r"localAdminRequiredSettingsFields = (\d+)", PAYLOAD).group(1))
        optional = int(re.search(r"localAdminOptionalSettingsFields = (\d+)", PAYLOAD).group(1))
        self.assertEqual(len(page_fields()), required + optional)

    def test_parser_no_longer_demands_a_fixed_field_count(self):
        self.assertNotIn("object.size() != 14", PARSER)
        self.assertIn("local_admin_settings::parse(", ADMIN)


if __name__ == "__main__":
    unittest.main()
