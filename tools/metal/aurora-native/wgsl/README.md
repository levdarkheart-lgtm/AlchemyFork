# Canonical Aurora shader inputs

These four production WGSL modules are the retained Aurora
`ee458fbf1d95e98c5b3a55c0027a523bb28d7e7f` files with only the four shader
patches from Aurora PR6141 applied. The scoped import is preserved byte for byte
from local source tree `0054342`. Its upstream head is
`e5b5a8bc7f95410e826e55721b830fb8879beae3` (merge
`73d0b91cb4b8756ffa2a459ebde40c7b08f2b290`). This is not a wholesale import
of those head files: their complete Git blob IDs differ because unselected
upstream changes outside the patch are deliberately excluded.

`IMPORT.json` is the unchanged historical import receipt. It records actual
bytes, upstream blob IDs and the compiler used for the original translation.
Its reference-control statement describes that original import, which reproduced
the original base bundle before generating the patched bundle. The production
translator now generates only the canonical `shaders/aurora/` bundle, in the
existing `alAuroraShaders` namespace. There is no runtime variant or fallback.

The original evaluation vendor directory, `common.wgsl`, `fsr.rs`, native host
graph, resources, bindings and uniform ABI remain unchanged. The translator
combines that original common module with these four patched modules. Current
source and generated identities are recorded in
`../translator/PROVENANCE.json`; reflection and binding checks compare the scoped
inputs against the retained base.

The inherited FidelityFX shader MIT notice and Aurora provenance remain in
`tools/metal/aurora-evaluation/vendor/aurora/NOTICE.md` and
`LICENSE-FidelityFX.txt`; the native host retains its separate GPL attribution.
Translation and ABI checks do not prove rendered equivalence or a speedup.
