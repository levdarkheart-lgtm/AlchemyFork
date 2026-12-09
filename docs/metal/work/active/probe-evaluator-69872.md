# Opaque reflection-probe evaluator

Doing on `codex/probe-evaluator-69872` from accepted main
`ab9843d898f2fb2b79ac5d0d61b98ef364f89d37`. The two-pass SSAO selection and
accepted four-ray SSR from PR #98 remain authoritative. This follow-up owns only
the opaque lighting resolve and the provenance of its existing probe constants.

The source-enabled ordinary profile attributed 70.75% of sampled shader cost
to probe evaluation, with 46.23% in accepted taps and 20.21% nested in SH.
The current packaged frame and both older retained inputs contain only
automatic probe spheres. The opaque-only specialization must preserve existing
probe order, caps, weights, SH coefficients, parallax and gloss. Mixed packs
keep their generic binding. New resources or publication stages require
measured benefit. Prior expanded SH storage and half-layout transfer failed
their complete cost comparison.
