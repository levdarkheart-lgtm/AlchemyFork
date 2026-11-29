import importlib.util
import json
from pathlib import Path
import tempfile
import unittest

spec = importlib.util.spec_from_file_location('viewer_logs', Path(__file__).resolve().parents[1] / 'viewer_logs.py')
logs = importlib.util.module_from_spec(spec)
spec.loader.exec_module(logs)


class LogCensusTests(unittest.TestCase):
    def test_census_omits_raw_sensitive_text_by_default(self):
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / 'private-account.log'
            source.write_text('Version: Alchemy\nWARNING # Texture: private-avatar /Users/person/private token=secret\nOpenHTJ2K decoder\nERROR: connection\n')
            result = logs.summarize(source, 4096)
        self.assertEqual({'WARNING': 1, 'ERROR': 1}, result['severity_counts'])
        self.assertEqual(1, result['event_mentions']['decoder_mention'])
        self.assertEqual(0, result['older_bytes_excluded'])
        public = json.dumps(result)
        for private in ['avatar', 'secret', '/Users', 'account']:
            self.assertNotIn(private, public)

    def test_bounded_tail_excludes_partial_first_line_and_counts_encoding_loss(self):
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / 'log'
            source.write_bytes(b'older\nWARNING: partly omitted\nERROR: retained\xff\n')
            result = logs.summarize(source, len(b'partly omitted\nERROR: retained\xff\n'))
        self.assertGreater(result['older_bytes_excluded'], 0)
        self.assertEqual({'ERROR': 1}, result['severity_counts'])
        self.assertEqual(1, result['lines_with_utf8_replacement'])

    def test_examples_redact_common_identifiers_and_require_review(self):
        line = ('ERROR: https://example.org/private 12.34.56.78:4 /Users/name/profile '
                'person@example.org aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee password=secret')
        redacted = logs.redact(line)
        for private in ['example.org', '12.34', '/Users', 'person@', 'aaaaaaaa', 'secret']:
            self.assertNotIn(private, redacted)
        with self.assertRaises(ValueError):
            logs.summarize('/absent', 0)


if __name__ == '__main__':
    unittest.main()
