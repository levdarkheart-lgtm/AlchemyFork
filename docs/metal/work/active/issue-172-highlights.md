# Issue172 — Basic Highlights response

Issue: https://github.com/levdarkheart-lgtm/AlchemyFork/issues/172. PPD874.
Isolated codex/issue-172-highlights, fetched main
 ee1586cc0da7b6923556e6504ec311fee95cb066. Existing accepted main behavior is
preserved. PPD872/873 and their exact initial ledgers are carried unchanged from
19d6794feb as registration lineage, without coat or Tab production changes.

Owner wants a balanced scene, no longer exact Firestorm parity. They report the
Basic Highlights control appears ineffective from minus1 to plus1. Screenshots
show master and Basic enabled. The current native source UI binding and CPU pack
read RenderColorGradeHighlights, clamp[-1,1] and multiply by0.3. The display-grade
shader adds (1-color)*scaled_amount*highlight_mask after tone mapping; this is
zero at white and changes sign above1. This source equation is a concrete lead,
not actual failing-draw attribution or proof the live setting did not bind.

Current owner viewer is release Alpha29/build70289/source3c152964d2, executable
SHA256 6b0f940ba9378a612b99c08fe5b079b9e1cbf2faefacd88ae959dbc2490395b1,
PID97557, normal profile and sole PNJ2K0.3.0. Actual log writer FD was verified.
Read-only watch attached21:33UTC after reading bytezero; startup live monitoring
was missed. It continues through owner actions; no agent launches/quits/restarts
or changes owner settings. Renderer no-error census is not a clean-content claim:
material/texture request failures and region/voice warnings remain inspected.

Capture correction: the rejected21:26 scene preceded the owner's physical HDR
switch; it was SDR display output despite internal HDR/bloom. Earlier original
PNGs are8-bit with cICP[12,13,0,1] and no gain map. Owner22:00:27 HEIC is10-bit
DisplayP3, ISO HDR gain map BaseHeadroom0/AlternateHeadroom3.321928(log2), ImageIO
HDR contentHeadroom9.999999 vs SDR1. The source image and gain map remain private.
The local image tool does not support original HEIC; an ImageIO SDR preview is
not a visual HDR judgment. HDR pixel/optical brightness is not inferred from PNG.
Last public display transition before that HEIC was22:00:07 activeH16; next is
22:00:30 suppressedH1. This correlation does not establish screenshot tool cause.

Next: actual failing pass/settings/constants and applicable control using existing
capture support, then focused GPU white/near-white/extended response. Current
process was launched without MTL_CAPTURE_ENABLED=1; supported capture requires
that launch-time condition. Prepare it for the next owner-coordinated ordinary
run, without another long Quit test or automatic relaunch. The visual-regression
skill requires actual failing-frame/pass evidence before changing the reported
rendered behavior; synthetic cases can prove separate defects but cannot close
this incident. No renderer behavior, look preset or native HDR rendition changed.

Owned scope: this ledger, PPD874, issue metadata and later qualified grading
control/tests if supported by actual evidence. Serialize shared shaders/pipeline.
Keep failed controls, other grading sections, supported tone maps, quality paths,
alpha and neutral/default output. Owner review remains separate; no source push,
PR, default merge, release or private-evidence upload is authorized.

## Owner capture clarification

Owner opens original HEIC in Preview on the same display and confirms it is much
closer to the viewer. Owner explicitly says ordinary screenshots look completely
burned white/overexposed while HDR capture is closer. The agent withdraws the
physical-HDR overexposure judgment made from SDR PNGs. Do not adjust the viewer
to compensate for that capture rendition. Whether the live HDR scene itself is
still unbalanced is a pending clarification; the live Highlights observation is
separate. No repeated capture, runtime/settings change or artistic preset applied.
Registration ff255a43a9 passes index/51-file harness/diff checks. Current source
is unchanged from main at all application and tool paths.

## Clarified live report and bounded GPU control

Owner clarifies the live HDR avatar looks somewhat overexposed in direct sun;
PNG conversion exaggerates it. This is precisely why they tried Highlights, which
appears unchanged at both extremes in the live view. This clarification preserves
the actual incident; capture-format correction does not dismiss it.

A regression is prepared in the existing EDR grading fixture. It executes the
actual display renderer, packer and loaded shader with a neutral ramp, endpoint
Highlights values(-0.3/+0.3 after the production UI scaling), headroom1/16 and
untoned/default ACES0.7. It checks lower white, adjustment direction above white,
near-black stability, finite/opaque output and master bypass. This is an
independent control-contract test, not the owner's actual avatar/draw evidence.
No production shader or renderer change. Build/execution results follow; expected
old-source failures are not a pass or a repair. Tab review app70293/source4abc9a1b0a
and its qualified branch/symbols stay preserved before build-tree reuse.
