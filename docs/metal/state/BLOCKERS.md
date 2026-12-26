# Reproducible blockers only

No Mac-local implementation blockers have been reproduced yet. Do **not** turn unknowns into blockers. Codex should reproduce/fix environment issues and continue on independent engineering work.

## Repository connection (resolved)

The initial harness session received a GitHub 404 under the former repository
name and delivered a local patch. On 26 December 2026 the GitHub connector
and SSH both reached `levdarkheart-lgtm/ReziumViewer` directly. The local
Git remote now uses that address. No access change is needed.

For each new actual blocker, record: `ID`, source SHA, host, exact command/exit code, observed error, suspected cause (labeled), attempted solutions, next independent work, and any owner input strictly required. Remove or mark resolved when proven fixed.
