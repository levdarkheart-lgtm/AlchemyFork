"""Compile two isolated source snapshots. Only the test translation unit sees ledger internals."""
import argparse
from pathlib import Path
import subprocess
import sys

here = Path(__file__).resolve().parent
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("sources", type=Path, help="directory with base/ and fast/ source snapshots")
parser.add_argument("include", type=Path, help="Boost include root")
parser.add_argument("out", type=Path)
parser.add_argument("mode", choices=["check", "sanitize", "bench", "counters"])
parser.add_argument("--trial", type=int, choices=[0, 1], help="exercise the instrumented trial selector")
a = parser.parse_args()
a.out.mkdir(parents=True, exist_ok=True)
base = a.sources / "base"
publication = (base / "alnativepublication.cpp").read_text().replace('#include "linden_common.h"', '')
(a.out / "publication.cpp").write_text(publication)
units = []
for name, folder in (("Reference", "base"), ("Candidate", "fast")):
    owner = a.sources / folder
    source = (owner / "alnativesourceworkingset.h").read_text().replace("private:", "public:")
    source += "\n" + (owner / "alnativesourceworkingset.cpp").read_text().replace(
        '#include "alnativesourceworkingset.h"', '')
    source = source.replace("ALNativeSourceWorkingSet", name).replace("sameOwner", name + "SameOwner")
    if a.mode == "counters":
        ledger = "std::map<Weak, Accounting, std::owner_less<Weak>>"
        assert source.count(ledger) == 1
        source = source.replace(ledger, "CountedMap<Weak, Accounting>")
    units.append(source)
(a.out / "versions.h").write_text("\n".join(units))
test = a.mode in ("check", "sanitize")
flags = ["-O3", "-DNDEBUG"] if a.mode != "sanitize" else [
    "-O1", "-g", "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-fno-omit-frame-pointer"]
if a.mode == "counters":
    flags.append("-DCOUNT_OPERATIONS")
if a.trial is not None:
    assert test
    flags.append(f"-DTRIAL_PATH={a.trial}")
cmd = ["xcrun", "clang++", "-std=c++23", *flags, "-I", base, "-I", a.out, "-I", a.include,
       here / ("differential.cpp" if test else "benchmark.cpp"), a.out / "publication.cpp",
       "-o", a.out / a.mode]
print(" ".join(map(str, cmd)), file=sys.stderr)
subprocess.run(cmd, check=True)
