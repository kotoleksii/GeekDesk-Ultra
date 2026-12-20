import importlib.util
import json
from pathlib import Path
import tempfile
import unittest

SPEC = importlib.util.spec_from_file_location("migration_preflight", Path(__file__).resolve().parents[1] / "tools/migration_preflight.py")
M = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(M)


class MigrationPreflightTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.identity = self.root / "v.json"
        self.identity.write_text(json.dumps({"m": M.MODEL, "v": M.VERSION}))

    def test_identity_matches_without_approval(self):
        r = M.report(self.identity)
        self.assertEqual(r["factory_identity"], "MATCH")
        self.assertEqual(r["installation"], "BLOCKED")
        self.assertEqual(r["loader"]["status"], "MISSING")

    def test_wrong_model(self):
        self.identity.write_text('{"m":"SmallTV-Pro","v":"Ultra-V9.0.50"}')
        self.assertEqual(M.report(self.identity)["factory_identity"], "MISMATCH")

    def test_wrong_version(self):
        self.identity.write_text('{"m":"SmallTV-Ultra","v":"Ultra-V9.0.51"}')
        self.assertFalse(M.identity_matches(self.identity))

    def test_duplicate_key(self):
        self.identity.write_text('{"m":"wrong","m":"SmallTV-Ultra","v":"Ultra-V9.0.50"}')
        with self.assertRaises(ValueError):
            M.identity_matches(self.identity)

    def test_bad_json(self):
        self.identity.write_text('{')
        with self.assertRaises(ValueError):
            M.identity_matches(self.identity)

    def test_oversize_identity(self):
        self.identity.write_bytes(b' ' * (M.MAX_IDENTITY_BYTES + 1))
        with self.assertRaises(ValueError):
            M.identity_matches(self.identity)

    def test_non_object(self):
        self.identity.write_text('[]')
        self.assertFalse(M.identity_matches(self.identity))

    def test_binary_budget_boundary_and_hash(self):
        f = self.root / 'loader.bin'
        f.write_bytes(b'\xe9' + b'\x00' * (M.LOADER_BUDGET - 1))
        result = M.report(self.identity, f, f)
        self.assertEqual(result['loader']['status'], 'BASIC_CHECK_ONLY')
        self.assertEqual(len(result['loader']['sha256']), 64)
        self.assertEqual(result['installation'], 'BLOCKED')
        self.assertFalse(result['image_format_verified'])
        f.write_bytes(f.read_bytes() + b'\x00')
        self.assertEqual(M.inspect_binary(f, M.LOADER_BUDGET)['status'], 'OVER_BUDGET')

    def test_wrong_header_and_short_header(self):
        f = self.root / 'candidate.bin'
        for data in (b'\x00' * 8, b'\xe9'):
            f.write_bytes(data)
            self.assertEqual(M.inspect_binary(f, M.LOADER_BUDGET)['status'], 'HEADER_REJECTED')

    def test_application_budget_is_independent(self):
        f = self.root / 'app.bin'
        f.write_bytes(b'\xe9' + b'\x00' * M.LOADER_BUDGET)
        self.assertEqual(M.inspect_binary(f, M.APP_BUILD_BUDGET)['status'], 'BASIC_CHECK_ONLY')
        self.assertEqual(M.inspect_binary(f, M.LOADER_BUDGET)['status'], 'OVER_BUDGET')


if __name__ == '__main__':
    unittest.main()
