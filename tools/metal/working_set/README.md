# Native source working-set comparison

This isolated macOS harness uses the reviewed source as the reference. It compiles two class names in one test translation unit with access to private ledger state. It removes the viewer precompiled header from the shared publication implementation. It does not link the viewer.

In a checkout with the Release dependencies installed, supply a Boost include root and the commit containing only the accounting change and unit tests as `BOOST` and `CORE`. The latter is the first commit after the reference on the Fix 2 branch.

```sh
out=$(mktemp -d)
mkdir "$out/base" "$out/fast"
ref=af9cbea51b89af534b589c109dac9db42b6d6a72
for name in alnativepublication.h alnativepublication.cpp alnativesourceworkingset.h alnativesourceworkingset.cpp
do
    git show "$ref:indra/llcommon/$name" > "$out/base/$name"
    git show "$CORE:indra/llcommon/$name" > "$out/fast/$name"
done
for mode in check sanitize bench counters
do
    python3 tools/metal/working_set/build.py "$out" "$BOOST" "$out/$mode" "$mode" || exit 1
done
"$out/check/check"
"$out/sanitize/sanitize"
"$out/bench/bench" "$REPLAY" 10
"$out/counters/counters" "$REPLAY" 2
```

For the selector checks, replace the fast snapshot with the instrumented sources and rebuild sanitize with `--trial 0` or `--trial 1`. The differential test normalizes identity by producer and ownership by control block. It checks ordered notification and destruction events as well as the ledger after each operation. Timing and implementation-specific diagnostic counters intentionally differ.

REPLAY is a whitespace-delimited integer file with one publication per line. Each line starts with frame and producer index, then triples of allocation index, capacity and image-only flag. Use dense zero-based indices. A minimal input is `0 0 0 128 0 1 256 1`. The review archive contains the numeric reconstruction used in testing. No user scene data is in this repository.

Round zero warms the fixture. Even rounds start with the reference. Synthetic age, capacity and shared workloads start with 3,600 residents. Setup, reader allocation and final cleanup are excluded. Timed admissions include State publication and any removals, and trim measures removal separately. Counts include subscript operations as searches and report hints separately. Hints can require further comparisons. Comparator counts include reverse validation but exclude linear duplicate checks. The counters build tracks calls to ordinary C++ new and peak changes in live allocator block sizes. It excludes allocator metadata, aligned allocations, stack and fixture memory. Resolution scratch uses 32 stack slots in the optimized implementation.
