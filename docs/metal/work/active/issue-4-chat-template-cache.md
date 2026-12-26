# Issue #4 — Layered chat templates and ordered XML copies

[GitHub #4](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/4) · PPD-647.
Integration base `748fd4c0b2` and shared defect checkpoint `b61996b812`.
Application source `43b926cf6a495126f2dcf16d139ddb0f69a77603`.

| Upstream | Adaptation |
| --- | --- |
| [Second Life 722cae50c7b4](https://github.com/secondlife/viewer/commit/722cae50c7b4b1b48bcd08596a73b6d95ae1d60a) | Chat checks emptiness against the existing display model. Its prior text accessor returned a reference. |
| [Second Life 18d2706ada69](https://github.com/secondlife/viewer/commit/18d2706ada694f36ea276ef7a6279f0d494637a0) | Deep copies retain sibling order and source lines, with independent nodes and attributes. |
| [Second Life 740ac4bd3adc](https://github.com/secondlife/viewer/commit/740ac4bd3adcab1e4e1acf9acec8e115383dd0cb) | The XUI factory caches parsed, layered chat headers and separators. Instances receive deep copies. The existing skin-folder setup invalidates the cache, including locale and scoped skin changes. |

Instance setup uses the existing XUI callback, file scope and post-build
paths. Review of the first implementation found that an unavailable header
could drop normal-style message text. The correction destroys any rejected
panel, displays literal metadata and continues through ordinary body,
notification and alert handling. A later message can retry a full header.

The same ARM64 Release XML fixture passed all 202 assertions in 17 cases.
The baseline failed three assertions covering direct and nested sibling
order and preservation of source lines. All modified production translation
units and the added chat fixture passed ARM64 Release compilation checks.
Local receipts are under `artifacts/metal/issue-4-chat-template-cache`.

The linked ARM64 Release headless-UI fixture passed all 36 assertions in
three cases without skips. It loads the actual default chat header and
separator, measures parsed-layer reuse, checks independent instances and
locale invalidation, and covers failed-load retry, text ordering and inline
editor content. It uses the literal editor fallback path with normal URL
parsing enabled. Receipt: `artifacts/metal/issues-2-7-validation/ctest-chat.log`.
Live Nearby Chat and IM review is pending.
