# Testing the maintained viewer

This guide applies to native ARM64 macOS. See [building](BUILD.md) for the shared
local/CI configuration and [code quality](../docs/QUALITY.md) for static analysis.
Upstream Linux/GL sanitizer, fuzzing and CI claims are preserved in the
[historical test guide](../docs/maintenance/archive/upstream-testing.md); they do
not describe checks that currently run for this fork.

The viewer's tests are [Catch2](https://github.com/catchorg/Catch2) v3, from vcpkg. They live beside the library they test, in `indra/<library>/tests/`, and are built only when the build is configured with `-DAL_BUILD_TESTS=ON`.

A library's test files build into one executable, a *test binary*, declared with `al_add_test_binary` (`indra/cmake/ALAddTestBinary.cmake`). Each file is still a CTest entry of its own, run in a process of its own. The harness every binary links is in `indra/test/`: the main, the state guard, the teardown, the matchers and what an `LL_ERRS` does.

## Choose checks for the change

| Change | Available proof | Separate remaining proof |
| --- | --- | --- |
| Documentation/register/harness | `python3 tools/metal/validate_harness.py` | Evidence truth and owner decisions require review |
| Python/shell tools | `python3 -m unittest discover -s tools/metal/tests -v`, representative workflow/failure cleanup | A mocked fixture does not prove a live viewer procedure |
| C++ application/policy | Native compile and relevant CPU CTests | GPU/rendered behavior when affected |
| MSL/backend ownership | Offline Metal compile, focused native Metal tests, API/GPU Validation | Actual displayed scene/feature coverage |
| Visual rendering | Matched dimensions/settings/camera and effective reconstruction, stationary/motion/settling cases | Owner scene acceptance recorded separately |
| Performance | A bounded question, source/build identity and comparable retained measurement | Component/replay time alone is not whole-viewer FPS |
| Distribution | Architecture, content, signing, provenance and checksums | Login/live stability and explicit publication approval |

Do not trigger a performance campaign for every bugfix. Tests unavailable on a
host are **not run**, never passing. Preserve original failures and report exactly
which targets/populations were checked. [Release gates](../docs/metal/VALIDATION.md)
remain distinct from routine PR validation; the [release guide](../docs/RELEASING.md)
identifies the checks actually run by each workflow.

Native compile CI uses `tools/metal/doctor.sh --toolchain-only`: it inventories
native tools and locates the offline Metal compiler without requiring a live GPU
device. Actual Metal compiler execution occurs during the native build.
The default local doctor still probes a physical Metal device. A skipped device
probe is explicitly unverified; neither mode establishes GPU test execution.

## Running

Configure the canonical tests mode, then build it before CTest:

```sh
AL_METAL_MODE=tests tools/metal/build.sh configure
AL_METAL_MODE=tests tools/metal/build.sh build
AL_METAL_MODE=tests tools/metal/build.sh test
```

The canonical wrapper excludes tests labelled `manual` or `combined_pending`
unless `AL_METAL_INCLUDE_MANUAL=1` is explicitly set. This exclusion still applies
when the caller selects names or labels, for example:

```sh
AL_METAL_MODE=tests tools/metal/build.sh test -R '^(llcommon_tests|llcorehttp_tests)/'
AL_METAL_MODE=tests tools/metal/build.sh test -L almetal
```

These are also the ordinary native CI selection rules. Name/label selection is
not an opt-in to a manual benchmark or an unqualified combined-process suite.
The wrapper keeps its exact-name exclusions independent of caller `-R`, `-L` and
`-LE` filters; repeated CTest `-LE` options alone would be conjunctive. Caller
`--exclude-from-file` lists are combined with the ordinary exclusions. This uses
CTest's JSON discovery and `--exclude-from-file` support from the pinned build
requirements, and fails closed if that support is unavailable.

Opt in only to the intended manual population. For example, benchmark runs should
remain isolated rather than competing with ordinary tests:

```sh
AL_METAL_MODE=tests AL_METAL_INCLUDE_MANUAL=1 tools/metal/build.sh test -L benchmark --parallel 1 -V
AL_METAL_MODE=tests AL_METAL_INCLUDE_MANUAL=1 tools/metal/build.sh test -L combined_pending -R '^llcommon_tests/'
```

Opt-in leaves the original labels and qualification status unchanged. A passing
`combined_pending` run is evidence for that invocation; it does not promote the
suite to qualified default coverage. Preserve failures, ordering/cleanup concerns
and any owner acceptance requirements before changing that status. Values other
than `0` or `1` for `AL_METAL_INCLUDE_MANUAL` are rejected.
CTest's `--rerun-failed` ignores selection/exclusion filters, so the ordinary
wrapper refuses it. Select ordinary reruns with `-R`, or explicitly opt in before
using that failed-test population; a prior manual failure must not silently enter
an ordinary rerun.

Set `AL_METAL_BUILD_DIR` and `AL_METAL_CONFIG` to select the execution context.
Ordinary runs reject caller `--test-dir`, `-C` and `--build-config` overrides so
discovery and execution cannot use different graphs and miss manual exclusions.
Script (`-S`/`--script`) and `--build-and-test` modes execute independent graphs;
ordinary runs reject them too. Use explicit manual opt-in or raw CTest when
deliberately invoking those modes.

The [build guide](BUILD.md) documents the wrapper's output and overrides. Raw
CTest does not inherit the wrapper's default exclusions. To inspect or select
tests directly, use an explicit exclusion on the configured build directory:

```sh
ctest --test-dir build-Darwin-ninja-os-arm64-tests -C Release -N
ctest --test-dir build-Darwin-ninja-os-arm64-tests -C Release --output-on-failure -LE '^(manual|combined_pending)$'
ctest --test-dir build-Darwin-ninja-os-arm64-tests -C Release -R '^llcommon_tests/' --output-on-failure -LE '^(manual|combined_pending)$'
ctest --test-dir build-Darwin-ninja-os-arm64-tests -C Release -L almetal --output-on-failure -LE '^(manual|combined_pending)$'
```

The `almetal` label selects native backend tests; it requires an available physical
Metal device for GPU cases. Select relevant CPU entries from `ctest -N`; the tree
has no universal label that proves every selected entry is CPU-only. Existing `gl`
tags may be inherited names and do not establish a live GL backend. Review test
source and prerequisites rather than treating a tag as capability proof.

- **One file:** each entry is `<binary>/<file stem>`, such as `llui_tests/altextview_test`.
  Run it through `ctest -R '^llui_tests/altextview_test$'`, or its binary with
  `"[#altextview_test]~[.]"`; `~[.]` excludes hidden cases.
- **One case:** give the binary its exact case name. A comma in a Catch2 spec
  means “or”, so names avoid commas.
- **Order:** `--order rand --rng-seed <n>`; declared order is the default.
- **Isolation:** `-DAL_TEST_PER_CASE=ON` configures per-case CTest entries for
  investigating shared-process state failures.
- **Logging:** `LOGTEST=DEBUG` logs as tests run; `LOGFAIL=DEBUG` retains logs for
  a failing case. `--al-log` also writes `<binary>.<pid>.log`.

Metal API/Shader Validation environment and target-specific setup belong to
[GPU validation](../.agents/skills/gpu-validation/SKILL.md). An ordinary almetal
CTest invocation does not itself assert that those validation layers were enabled.
Do not run builds, static analysis or unrelated tests during performance collection.

## Writing a test

Add the file to the `SOURCES` of its library's binary. Its stem names its entry and its tag, so a stem is unique within a binary, and a file is in one binary.

```cpp
#include "linden_common.h"

#include "lldate.h"

#include <catch2/catch_test_macros.hpp>

namespace
{
    TEST_CASE("lldate: a date round-trips through its ISO-8601 text", "[lldate]")
    {
        const LLDate date("2026-10-14T05:30:00Z");
        CHECK(LLDate(date.asString()) == date);
    }
}
```

- **Names:** `"<group>: <what it checks>"`, unique within the binary, ignoring case, since Catch2 matches names that way and CTest accepts duplicates silently. No commas: write "twenty thousand" for 20,000.
- **Tags:** `[<group>]` on every case, plus `[gl]`, `[python]` or `[slow]` where they apply. A file whose SLua cases should run again under Luau's new type solver is listed in its binary's `RERUN_SOURCES` instead of tagged: the rerun sets `AL_TEST_LUAU_SOLVER=new`, which those files read to choose the solver.
- **`CHECK` by default:** a case goes on after a failed `CHECK`, so a run reports every failure. Use `REQUIRE` only where going on could only crash or measure nothing: a pointer, an optional, an index, a size that what follows reads through.
- **Saying why:** a scoped `INFO`, or `CAPTURE` for values. An `UNSCOPED_INFO` goes with the next assertion, whichever it is, so one made inside a helper the check calls takes it. Prefer a scoped `INFO` around a block.
- **Matchers** (`altestmatchers.h`):
  - `WithinBits(expected, frac_bits)` compares floats as `is_approx_equal_fraction` does;
  - `WithinDistance(expected, distance)`;
  - `LLSDEquals(expected)` compares all the way down and says where two LLSDs part;
  - `MemoryMatches(data, size)`.
- **Fixtures:** `TEST_CASE_METHOD(<fixture>, ...)`. A fixture is made afresh for every case. A sequence whose steps depend on one another is one case with `SECTION`s.

### Linkage

Everything a test file defines goes in an anonymous namespace. A test binary is many files in one executable, and two files' helpers of one name would be one function to the linker.

- **Types production code befriends by name are the exception.** Each lives in `namespace ll_test`, and is declared there by the header that befriends it:
  - `llfontregistry_data` and `llfontregistry_gl_data` (`llrender/llfontregistry.h`);
  - `UIImageProbe` (`llrender/lluiimage.h`);
  - `VertexBufferProbe` (`llrender/llfonttextcache.h`);
  - `RenderProbe` (`llrender/llrender.h`);
  - `TextViewProbe` (`llui/text/altextview.h` and `altextruler.h`);
  - `alincludesearch_data` (`alscript/preprocessor/alincludesearch.h`).
- **Internal is not enough for LL's name-keyed registries.** `LLSingleton`, `LLInstanceTracker` and `LLThreadLocalSingletonPointer` key on `typeid(T).name()`, which is `(anonymous namespace)::X` for every anonymous `X`. A type used with one of them needs a name unique across the tree.
- **Nothing at namespace scope may do anything.** No settings group, work queue, singleton, window, file or environment variable is made or touched there. Every file's initialisers run in every process of its binary, whichever file the process runs. Make such things in a fixture, or in a function's static in the binary's support library.

### Fakes

- **The real class wins over a fake:** declare a real `LLControlGroup` control rather than stubbing `getString`.
- **One home per binary:** where a fake is needed, it lives in the binary's fakes library (`<library>_test_fakes`, a `SUPPORT` object library), one definition of each. Test files hold none.
- **A fake that would replace code another test uses** keeps its test in a binary of its own (`UNIT`, below) until the fake can go.
- **`--allow-multiple-definition`, `/FORCE` and `-z muldefs` are never used.** They are how a fake silently wins. Apple's linker only warns about a duplicate strong symbol under `-dead_strip`, and keeps the first.

### What a case leaves behind

The **state guard** compares a set of process facts after every case with what they were before the first. A difference fails that case, by name: "left gFloaterView null", "changed the cwd", "set env AL_X".

- **Where the checks live:**
  - **The harness's own, in every binary:** the working directory, the environment, the floating-point control state, the C locale, the APR pool, the LLTrace master recorder, the `LLApp` and LLError's fatal function.
  - **Each library's:** registered in an object library, `<library>_test_checks`, which a binary takes in `SUPPORT`. llcommon's watch the live thread pools and work queues and LLError's default level. llui's watch focus, capture, the floater view and the colour table, and also clear what a frame leaves (popovers, the mortician).
- **Put back what you change, by RAII,** so a failed `REQUIRE` puts it back too.
- **Process-lifetime state a case is allowed to make**, such as a cache filled once or a worker thread made once, is accepted with `ll_test::StateGuard::accept()` as it is made.
- **Process-wide fixtures have one owner and an explicit end.** The headless UI (`ll_test::HeadlessUI::get()`) and the native UI session (`ll_test::uiMetal()`) are one per process. Each ends through `ll_test::Teardown::add`, run by the main while APR and the log are still up, and never in static destruction.

### Other harness pieces

- **An `LL_ERRS`** throws `ll_test::FatalError` in a test, so `REQUIRE_THROWS_AS(..., ll_test::FatalError)` checks one.
- **A child process of the test's own making:** register it with `AL_TEST_HELPER(name)`, and launch the binary with `ll_test::Helper::argument(name)`. The main then runs only that helper.
- **The running case's name:** `ll_test::currentTestName()`.
- **Built with ThreadSanitizer:** `ll_test::THREAD_SANITIZER` (`altestsanitizer.h`). Its own call stack holds `THREAD_SANITIZER_FRAMES` frames, past which a process falls over with no report, so a case that recurses deeper on purpose is passed over under it.

## Binaries

```
al_add_test_binary(<name> PROJECT <project> SOURCES <test file>...
                   [UNIT <file>...] [LIBRARIES <target>...] [SUPPORT <object library>...]
                   [INCLUDES <dir>...] [DEFINES <define>...] [ENVIRONMENT <VAR=value>...]
                   [PYTHON] [ISA_TIER <tier>] [RESOURCE_LOCK <name>...] [LAUNCHER <command>...]
                   [RERUN <run> RERUN_SOURCES <file>... RERUN_ENVIRONMENT <VAR=value>...]
                   [BENCH_SOURCES <file>...] [COMBINED])
```

A binary is a link set. Its files share their libraries, their fakes and their defines. The comment above the function in `ALAddTestBinary.cmake` is its reference. In short:

- **`UNIT`** compiles the library's own files into the binary in place of linking the library, for a test that stubs what they call. Such a test is a binary of its own.
- **`SUPPORT`** names object libraries linked whole: fakes and checks. A case or listener in a static archive would be dropped by the linker.
- **`PYTHON`** gives entries the interpreter, and registers them disabled without one that has `llsd`.
- **`ISA_TIER`** is an inherited helper for x86-64 tier variants; it does not add
  Intel/Rosetta support to this ARM64-only product.
- **`RERUN`** runs some files a second time with more environment. alscript's SLua tests run again under Luau's new solver, as `alscript_tests_newsolver/<file stem>`, with `AL_TEST_LUAU_SOLVER=new`.
- **`<binary>/stray_cases`** fails when a case belongs to no file's entry, such as one written in a header.
- **`<binary>/combined`** runs every file in one process. It is labelled `combined_pending` and `manual`, outside the ordinary wrapper run, until the binary's files are known to share a process. The source's explicit `COMBINED` declaration gives it the qualified `combined` label; opting into a pending suite does not change that declaration or establish qualification.

## Benchmarks

A benchmark file goes in its library's binary under `BENCH_SOURCES`. It gets one entry, `bench/<binary>/<stem>`, labelled `benchmark` and `manual`, which `BUILD_AND_RUN_BENCHMARKS` runs (`ctest -L benchmark -V`). Each entry runs alone and reports to the console and to `Testing/benchmarks/<binary>_<stem>.xml`.

```cpp
#include "altestbenchmark.h"

namespace
{
    TEST_CASE("alregex_bench: group members with a date read from each row", "[alregex_bench][!benchmark]")
    {
        ll_test::skipUnlessOptimised();
        const ALRegex     expression("([0-9]{1,2})/([0-9]{1,2})/([0-9]{4})");
        const std::string when = "09/23/2026";
        BENCHMARK("a date's pattern compiled once, re2")
        {
            ALRegexMatch result;
            return expression.match(when, &result) ? result.length(3) : 0;
        };
    }
}
```

- **Tag every case `[!benchmark]`.** It hides the case from every test run, and `ll_test::skipUnlessOptimised()` skips it outside an optimised build.
- **Return what the body made**, or pass it to `Catch::Benchmark::keep_memory`, so the optimiser cannot drop the work.
- **Setup goes before the `BENCHMARK`.** Catch2 calls the body many times: a warm-up, an estimate, then 100 samples. Each call must measure the same thing, so a body that changes what it measures puts it back, or alternates through a counter it captures: a character typed, then taken away.
- **Keep the measured code's surroundings as the real code has them.** A kernel run over arrays in a static reloads their bounds for every element, since any store might have moved them. Give each call local views.
- **Name each benchmark** for what one call covers: `"setAllDot3, 4,096 elements, cached"`. The comma rule is for case names; benchmark names are not test specs.

## Sanitizers and hostile-input tests

Use focused ASan/UBSan tests on the supported native compiler when investigating
memory/undefined behavior, with the actual target's supported configuration and
runtime dependencies recorded. Source labels and archived Linux presets do not
prove a macOS sanitizer job exists. Do not claim ThreadSanitizer, fuzzing or
whole-viewer sanitizer qualification without an executed native configuration.

Keep the test harness's `SUMMARY:` failure detection, state guards and meaningful
regression assertions. A justified third-party suppression needs its cause, scope
and version in the suppression record; do not hide an owned-code defect.
`indra/lscript/tests/regressions/` retains hostile scripts and expected outcomes;
its compiler/VM is a test-only reference. The archived test guide explains the
inherited libFuzzer procedures and their limits for adapting a focused native run.

## Upstream tests

Linden Lab's inherited TUT tests are converted to the current Catch2 harness when
selected for intake. `scripts/testing/tut2catch.py` needs the old TUT headers and
an old checkout's compile flags; it is a historical migration helper, not the
maintained native test runner. Preserve source lineage and focused validation via
[upstream-intake](../.agents/skills/upstream-intake/SKILL.md).
