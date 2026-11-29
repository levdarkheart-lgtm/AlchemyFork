#!/usr/bin/env python3
"""Regenerate compact open-work metadata; the PPD register remains authoritative."""
import argparse
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2]
SOURCE = 'docs/metal/POST_PORT_DEFECTS.md'


def collect(text):
    headings = list(re.finditer(r'^## (PPD-\d{3}) — (.+)$', text, re.MULTILINE))
    defects = []
    for index, heading in enumerate(headings):
        end = headings[index + 1].start() if index + 1 < len(headings) else len(text)
        fields = dict(re.findall(r'^- ([A-Za-z][A-Za-z ]*):[ \t]*(.*)$', text[heading.end():end], re.MULTILINE))
        if fields.get('Status') in {'open', 'investigating', 'ready_for_owner', 'deferred'}:
            defects.append(dict(id=heading.group(1), title=heading.group(2),
                                status=fields['Status'], next_action=fields['Next action']))
    return dict(version=1, source=SOURCE, defects=defects)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--list', action='store_true', help='print compact matching work instead of writing the index')
    parser.add_argument('--status', choices=['open', 'investigating', 'ready_for_owner', 'deferred'])
    parser.add_argument('--search', default='', help='case-insensitive title, ID or next-action substring')
    args = parser.parse_args()
    result = collect((ROOT / SOURCE).read_text())
    if args.list:
        for item in result['defects']:
            if args.status and item['status'] != args.status:
                continue
            if args.search.lower() not in ' '.join(item.values()).lower():
                continue
            print(f'{item["id"]} [{item["status"]}] {item["title"]}\n  {item["next_action"]}')
        raise SystemExit(0)
    if args.status or args.search:
        parser.error('--status/--search require --list; the saved index must remain complete')
    target = ROOT / 'docs/maintenance/open-defects.json'
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(json.dumps(result, indent=2) + '\n')
    print(f'{len(result["defects"])} unresolved records indexed; statuses unchanged')
