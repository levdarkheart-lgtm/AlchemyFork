# Issue #3 — Bounded legacy Xfer cache names

[GitHub #3](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/3) · PPD-646.
Integration base `748fd4c0b2` and shared defect checkpoint `b61996b812`.
Application source `d70af58398d35ee837340c87e005d16861abe230` adapts
[Alchemy b083416b3bf8](https://github.com/AlchemyViewer/Alchemy/commit/b083416b3bf880c7cb30edbf75f04408274158e9)
and [1e62eff0b43a](https://github.com/AlchemyViewer/Alchemy/commit/1e62eff0b43a136fd5f605ed79c2ec65b97e17c2).

The prefix test reads only the supplied view. The recipient copies the
residual name before replacing the original storage and applies the cache
filename policy separately. The validator recognizes ASCII letters, digits,
underscore and hyphen before the existing lowercase `.tmp` suffix. Cache
length limits, directory authorization and transfer settlement use the
existing rules.

The ARM64 Release Xfer manager and Xfer file suites passed. The manager
suite passed 226 assertions in 18 cases, including the actual request
handler over loopback under `en_US.ISO8859-1`. Unauthorized names leave no
transfer. A unique absent ASCII cache name reaches the ordinary not-found
reply. The sanitizer check used the actual two validators and covered
non-terminated short views, every high-bit byte and length boundaries.
PPD-018 retains the earlier transfer-authorization history. Local receipts
are under `artifacts/metal/issue-3-xfer-cache-names`.
