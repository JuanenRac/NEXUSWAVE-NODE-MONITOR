"""NEXUSWAVE-NODE-MONITOR - the PC program reading a composite from the standard input.

Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

The program is the one ctest builds in build/tests; without it those tests are skipped.
"""
import json
import math
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PROGRAM = ROOT / "build" / "tests" / "mpx_monitor"


@unittest.skipUnless(PROGRAM.is_file(), "mpx_monitor is not built")
class MonitorInputTest(unittest.TestCase):
    def test_a_piped_composite_is_measured_and_marked_as_simulated(self):
        # Four seconds of a pilot of 9 % at 192 kHz.
        second = struct.pack("<192000f", *(0.09 * math.sin(2 * math.pi * 19000 * n / 192000) for n in range(192000)))
        done = subprocess.run([str(PROGRAM), "--file", "-", "--rate", "192000", "--every", "2", "--simulated", "--config",
                               str(ROOT / "config")], input=second * 4, capture_output=True, timeout=120, check=False)
        self.assertEqual(done.returncode, 0, done.stderr)
        messages = [json.loads(line) for line in done.stdout.decode().splitlines()]
        self.assertEqual([message["source"] for message in messages], ["mpx-monitor-sim"] * 2)
        self.assertAlmostEqual(messages[-1]["payload"]["metrics"]["pilot_percent"], 9.0, delta=0.2)
        self.assertIn(b"SIMULATED second=", done.stderr)
        # The RDS decoded so far goes with each printed second; a bare pilot carries none.
        self.assertEqual(done.stderr.count(b"SIMULATED rds none"), 2)


if __name__ == "__main__":
    unittest.main()
