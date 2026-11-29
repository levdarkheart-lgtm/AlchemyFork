# Code quality

The native compiler's existing warnings and `-Werror` remain the first gate.
Run the supported [build](../doc/BUILD.md), including its Metal compiler step.
C++ static analysis is a separate check; it does not verify Metal execution,
rendered quality, GPU lifetime correctness or owner acceptance.

## Local and CI command

Install Homebrew `llvm` and the Python dependencies in `tools/metal/requirements.txt`.
The initial baseline uses LLVM **23.1.6** clang-tidy. The runner requires LLVM 23
and rejects baseline comparison across a different full tool version or check/scope
configuration. This makes a tool upgrade an intentional reviewed baseline change.

```sh
AL_METAL_MODE=tests tools/metal/build.sh bootstrap
AL_METAL_MODE=tests tools/metal/build.sh configure
python3 tools/quality/analyze.py \
  --build-dir build-Darwin-ninja-os-arm64-tests \
  --clang-tidy "$(brew --prefix llvm)/bin/clang-tidy" \
  --output artifacts/quality
```

Use the actual generated ARM64/macOS Release compilation database from this
checkout. Generated headers and configured public dependencies must exist. The
runner removes binary Apple PCH consumption for LLVM compatibility while retaining
the generated textual prefix header and actual defines, include paths, SDK and
target flags. It does not rebuild the application with a different compiler.

`report.json` records source/tree identities, dirty-source/diff and untracked-content identities, tool/check configuration, TU counts,
exclusions, each parse/timeout failure, selected findings and new findings. Per-TU
YAML/log receipts remain local. Missing commands, empty coverage, parse failures,
timeouts and tool drift fail; unavailable analysis is never a passing result.

The PR native job invokes the same runner. Its stable initial scope is declared
in [scope.json](../tools/quality/scope.json). The selected checks cover core Clang
Analyzer correctness, C++ allocation/deallocation, malloc, use after move,
dangling handles, suspicious sizeof and memset. This deliberately small gate
avoids mass formatting and modernization changes.

## Baseline and coverage

[baseline.json](../tools/quality/baseline.json) is the inherited-finding and coverage
receipt. Its selected C++ owner families (common, HTTP, filesystem and image) plus explicit
message/viewer/window/decoder files are the initial enforced scope, **not full
repository coverage**. Header findings reached by those TUs are included; shared locations
are deduplicated. The initial owner-family selection also includes one compiled HTTP example; its
finding is labeled nonshipping in [initial triage](maintenance/QUALITY_TRIAGE.md).
Other TUs, generated/vendor/test code, Objective-C++ outside the
selected scope, and Metal are excluded as reported. Use `--all` for a broader
first-party C/C++/Objective-C++ survey and inspect the resulting failures and costs
before expanding the enforced scope. Scope or selected-unit drift also requires
an explicit baseline refresh; it cannot silently reduce coverage. Apple SDK extensions can require additional
toolchain compatibility work. Never suppress parsing errors to inflate coverage.

The gate compares selected findings by source path, check, message and source-line
content, retaining occurrence counts while tolerating line-number movement. New
findings fail. A changed source line at an inherited finding requires review.
Compiler diagnostics stay in the per-TU logs; ordinary compilation governs them.

For an intentional baseline update, first review every added finding and scope or
tool change. Reproduce significant findings in production source, record confirmed
defects or unproved reports under stable PPD IDs and select a maintenance issue.
Then rerun the exact command with `--write-baseline`, inspect the JSON diff and
commit it with the rationale and original proof. Do not baseline a parse failure. Baseline writes require clean `indra` source.
Use a narrowly scoped `NOLINT(check-name)` only with a source comment explaining the
actual invariant and a reviewable proof; avoid file-wide wildcard suppressions.

## SonarQube Cloud OSS dashboard

The public repository is a candidate for SonarQube Cloud's open-source offering.
Use CI-based CFamily analysis on the **same native Mac and filesystem** as the
compile database; [Cloud prerequisites](https://docs.sonarsource.com/sonarqube-cloud/analyzing-source-code/languages/c-family/prerequisites.md)
support Apple Silicon. The [scan action](https://github.com/SonarSource/sonarqube-scan-action)
accepts the real database through `sonar.cfamily.compile-commands`. AutoConfig or
automatic analysis can be useful for discovery but does not prove native target
coverage. Do not substitute a Linux analysis with guessed macOS headers.

[sonar-project.properties](../sonar-project.properties) prepares shared source
scope without credentials or invented account keys. Remaining external setup:
the owner imports the public GitHub repository into an eligible Cloud organization,
confirms the offered OSS plan and project key, disables Automatic Analysis when
enabling CI analysis, and supplies `SONAR_TOKEN` as a secret plus organization and
project key as repository variables. Use the optional manual dashboard workflow
after this setup. No Cloud account, token, dashboard result or quality gate has
been created by this transition.

Check the current [Community Build language matrix](https://docs.sonarsource.com/sonarqube-community-build/analyzing-source-code/languages/overview)
before choosing a self-hosted product; do not assume its free distribution provides
the official C++/Objective-C analyzer. Dashboard activation is independent of the
local correctness gate and does not block repository work.
