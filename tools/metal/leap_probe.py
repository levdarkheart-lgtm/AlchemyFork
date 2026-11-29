#!/usr/bin/env python3
"""LEAP live Alchemy graphics + agent-position observer.

Started by the viewer via --leap. Requires Python package `llsd` (pip install llsd).
The public LLAgent LEAP API does not expose the current region name; this script
intentionally DOES NOT invent it. Check region in viewer UI or use validated
world-global coordinates from a reference run.
"""
from __future__ import annotations

import argparse
import datetime as dt
import json
import math
import os
from pathlib import Path
import select
import sys
import time
import uuid

try:
    import llsd
except ImportError:
    print('LEAP probe requires Python package llsd: python3 -m pip install llsd', file=sys.stderr)
    sys.exit(2)


class Stream:
    def __init__(self):
        self.pending = bytearray()
        self.fd = sys.stdin.buffer.fileno()

    def recv(self, timeout=5):
        deadline = time.monotonic() + timeout
        while True:
            colon = self.pending.find(b':')
            if colon >= 0:
                head = bytes(self.pending[:colon])
                if len(head) > 12 or not head.isdigit():
                    raise ValueError('Invalid LEAP packet header')
                length = int(head)
                if length > 2_000_000:
                    raise ValueError('Unexpected huge LEAP packet')
                end = colon + 1 + length
                if len(self.pending) >= end:
                    payload = bytes(self.pending[colon + 1:end])
                    del self.pending[:end]
                    return llsd.parse(payload)
            delay = deadline - time.monotonic()
            if delay <= 0:
                raise TimeoutError('LEAP viewer response timed out')
            if not select.select([self.fd], [], [], delay)[0]:
                raise TimeoutError('LEAP viewer response timed out')
            block = os.read(self.fd, 8192)
            if not block:
                raise EOFError('Viewer closed LEAP pipe')
            self.pending.extend(block)

    def send(self, pump, data):
        payload = llsd.format_notation({'data': data, 'pump': pump})
        if isinstance(payload, str):
            payload = payload.encode('utf-8')
        sys.stdout.buffer.write(str(len(payload)).encode('ascii') + b':' + payload)
        sys.stdout.buffer.flush()


class Probe:
    def __init__(self, stream: Stream, reply: str):
        self.stream = stream
        self.reply = reply

    def query(self, pump: str, op: str, **kwargs):
        reqid = uuid.uuid4().hex
        data = {'op': op, 'reply': self.reply, 'reqid': reqid, **kwargs}
        self.stream.send(pump, data)
        until = time.monotonic() + 5
        while True:
            response = self.stream.recv(max(0.001, until - time.monotonic()))
            payload = response.get('data', {})
            if payload.get('reqid') == reqid:
                if 'error' in payload:
                    raise RuntimeError(f'{pump}.{op}: {payload["error"]}')
                return payload
            if time.monotonic() >= until:
                raise TimeoutError(f'Missing matching reply for {pump}.{op}')


def safe_json(data):
    if isinstance(data, dict):
        return {str(k): safe_json(v) for k, v in data.items()}
    if isinstance(data, (tuple, list)):
        return [safe_json(x) for x in data]
    if isinstance(data, (int, float, bool)) or data is None:
        return data
    return str(data)


def sample(probe: Probe, run: dict) -> dict:
    agent = probe.query('LLAgent', 'getID')
    pos = probe.query('LLAgent', 'getPosition')
    settings = {}
    for key in run['asserted_graphics']:
        value = probe.query('LLViewerControl', 'get', group='Global', key=key)
        if value.get('name') != key or 'value' not in value:
            raise ValueError(f'No active value for required setting {key}')
        settings[key] = safe_json(value['value'])
    agent_id = str(agent.get('id', ''))
    coords = safe_json(pos.get('region'))
    global_pos = safe_json(pos.get('global'))
    populated = (isinstance(coords, list) and len(coords) == 3 and
                 all(isinstance(n, (int, float)) and math.isfinite(n) for n in coords) and
                 any(abs(n) > 0.001 for n in coords))
    logged_in = agent_id.lower() not in ('', 'null', '00000000-0000-0000-0000-000000000000') and populated
    return {'source': 'leap', 'pid': run['pid'], 'observed_at_utc': dt.datetime.now(dt.timezone.utc).isoformat(),
            'logged_in': logged_in, 'region': None, 'position': coords,
            'global_position': global_pos, 'graphics': settings}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--run-dir', required=True)
    args = parser.parse_args()
    out = Path(args.run_dir) / 'leap-latest.json'
    try:
        stream = Stream()
        intro = stream.recv(25)
        probe = Probe(stream, intro['pump'])
    except (TimeoutError, ValueError, KeyError, EOFError) as exc:
        print(f'LEAP intro failed: {exc}', file=sys.stderr)
        return 2
    while True:
        try:
            run_file = Path(args.run_dir) / 'run.json'
            if not run_file.is_file():
                time.sleep(1)
                continue
            run = json.loads(run_file.read_text('utf-8'))
            observed = sample(probe, run)
            if observed['logged_in']:
                temp = out.with_suffix('.tmp')
                temp.write_text(json.dumps(observed, indent=2, sort_keys=True) + '\n', 'utf-8')
                os.replace(temp, out)
            time.sleep(3)
        except EOFError:
            return 0
        except (Exception,) as exc:
            # Keep polling while the user is on the login screen or APIs initialize.
            print(f'LEAP waiting for viewer state: {type(exc).__name__}: {exc}', file=sys.stderr)
            time.sleep(3)


if __name__ == '__main__':
    sys.exit(main())
