#!/usr/bin/env python3
"""Bounded offline log census. Default output includes no raw log text or paths.

Classification is descriptive and does not establish decoder identity or a cause.
Optional redacted examples still require human privacy review before sharing.
"""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import re

SEVERITY = re.compile(r"\b(FATAL|ERROR|WARNING|WARN)\b(?=\s*[:#\]])")
EVENTS = {
    "startup": re.compile(r"Started logging to|\bVersion:"),
    "shutdown": re.compile(r"Goodbye|App Shutdown|Exiting application", re.I),
    "teleport": re.compile(r"teleport", re.I),
    "decoder_mention": re.compile(r"[Pp][Nn][Jj]2[Kk]|OpenHTJ2K|OpenJPEG|Kakadu"),
    "crash_metadata": re.compile(r"^(Exception Type|Termination Reason|Crashed Thread):"),
}


def redact(line):
    line = re.sub(r"\b[0-9a-fA-F]{8}(?:-[0-9a-fA-F]{4}){3}-[0-9a-fA-F]{12}\b", "<uuid>", line)
    line = re.sub(r"(?:https?|secondlife)://\S+", "<url>", line, flags=re.I)
    line = re.sub(r"(?:/Users/|/private/|/tmp/)\S+", "<local-path>", line)
    line = re.sub(r"\b\d{1,3}(?:\.\d{1,3}){3}(?::\d+)?\b", "<address>", line)
    line = re.sub(r"[\w.+-]+@[\w.-]+\.[A-Za-z]{2,}", "<email>", line)
    line = re.sub(r"(?i)(?:password|passwd|token|authorization|cookie|capability)\s*[:=].*", "<redacted-field>", line)
    return line[:240]


def summarize(path, max_bytes, include_examples=False):
    if max_bytes < 1 or max_bytes > 256 * 1024 * 1024:
        raise ValueError('max_bytes must be between 1 and 256 MiB')
    path = Path(path)
    size = path.stat().st_size
    # Do not read unbounded rotating files or calculate a misleading full-file hash.
    with path.open('rb') as stream:
        offset = max(0, size - max_bytes)
        stream.seek(offset)
        data = stream.read(min(max_bytes, size - offset))
    size_after = path.stat().st_size
    if offset:
        newline = data.find(b'\n')
        data = data[newline + 1:] if newline >= 0 else b''
    counts, events, examples = Counter(), Counter(), []
    replacement_lines = 0
    lines = data.decode('utf-8', errors='replace').splitlines()
    for number, line in enumerate(lines, 1):
        replacement_lines += '\ufffd' in line
        severity = SEVERITY.search(line)
        if severity:
            counts['WARNING' if severity[1] == 'WARN' else severity[1]] += 1
            if include_examples and len(examples) < 12:
                examples.append({'line_in_analyzed_tail': number, 'text': redact(line)})
        for key, pattern in EVENTS.items():
            if pattern.search(line):
                events[key] += 1
    result = {'file_bytes_at_start': size, 'file_bytes_at_finish': size_after,
              'file_size_changed_during_read': size != size_after,
              'analyzed_bytes': len(data),
              'analyzed_tail_sha256': hashlib.sha256(data).hexdigest(),
              'older_bytes_excluded': size - len(data), 'lines': len(lines),
              'lines_with_utf8_replacement': replacement_lines,
              'severity_counts': dict(counts), 'event_mentions': dict(events),
              'interpretation': 'Mentions and severities only; no causal or completeness claim'}
    if include_examples:
        result['examples_requiring_privacy_review'] = examples
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('input', nargs='+', type=Path)
    parser.add_argument('--output', required=True, type=Path)
    parser.add_argument('--max-bytes', type=int, default=8 * 1024 * 1024)
    parser.add_argument('--include-examples', action='store_true')
    args = parser.parse_args()
    if args.output.exists():
        parser.error('output already exists; keep the previous receipt')
    try:
        result = {'schema': 1, 'inputs_in_argument_order': [
            summarize(p, args.max_bytes, args.include_examples) for p in args.input]}
        with args.output.open('x') as stream:
            args.output.chmod(0o600)
            json.dump(result, stream, indent=2)
            stream.write('\n')
    except (OSError, ValueError) as exc:
        parser.exit(2, f'Log census failed: {exc}\n')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
