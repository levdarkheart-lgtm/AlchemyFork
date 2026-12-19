# Issue150 — expanded emoji picker category strip

> Sibling-task record preserved from local3812829de2 to retain reserved PPD860.
> Emoji source changes are not part of this interpolation/SSR branch.


Baseline origin/mainaec7b4c771a3a73143b853a7b448175001b7bf34, isolated
codex/issue-150-emoji-picker. PPD860 registered before repair; source push and
owner verification remain pending. Separate Issue149 exposure audit is preserved.

Owner More→ChooseEmoji screenshot shows ordinary body emoji and tone controls,
but almost all category symbols blank except the light bulb. Tone squares are
intentional Fitzpatrick modifier choices. Source-only originalAlchemy822 shares
the layout; there is no proven new SSR/interpolation cause.

LLFloaterEmojiPicker::fillGroups selects EmojiLarge in equal-width LLButtons.
At308width and11groups each cell is28; LLButton default horizontal padding4+4
leaves20 for its label. Grid emoji have28 without those text margins. Native
font rendering rejects an entire cluster when the bitmap cannot fit. This is a
source-consistent hypothesis; actual font control and widened owner UI are next.
Preserve whole-cluster clipping, color/gray state, tone selection, search, recents,
preview, chat insertion, resizing and languages. No general renderer workaround.

The running installed Alchemy Native Preview70196 PID1539 uses the normal profile;
CUA read shows its current world/inventory, with picker closed. No UI action,
camera/settings modification or restart by this task. Kernel executable and
writerFD verified. A private watcher scans from byte0 then follows; its pre-attach
startup was not observed live. Normal appearance/health is not inferred solely
from missing errors. Source/artifact hashes and sanitized warning summaries stay
private. Raw owner screenshot includes private conversation context.

## Source-confirmed layout and bounded repair

Independent installed Noto-COLRv1 bounds and actual production COLRv1 painter
measurements reproduce the first screenshot: at Large13pt/DPI96 and scales1,
1.5,2 every category except light-bulb exceeds the current20logicalpx label
budget; all fit the full28px cell. The CPU painter uses production source and
pinned FT/HB with foundational logging/type stubs; it is not an actual LLButton
or GPU/UI replay. Positive grayscale ink is present. Source traces actual
LLFontGL whole-cluster rejection at that budget. No missing glyph/font/VS16 or
color/gray implementation defect is established. Keep global clipping intact.

The owner answered widening did not help, then supplied a wider image whose
category row contains all icons. Their follow-up clarifies confusion about the
skin-tone blocks; those are normal preference controls, explained without a
behavioral change. The independent narrow category clipping defect remains
source-confirmed by glyph budget and the two displayed widths, not an asserted
owner acceptance of a candidate.

Repair sets pad_left/right0 only on the category LLButton params during creation.
This preserves the existing font, selection/hover gray/color styling, tone strip,
body, labels, dictionary and resizing logic. No per-frame work, font-renderer
change, new diagnostic/helper or user preference is added. A broad mocked fixture
would mirror this2-field correction, so retain direct painter evidence and run
existing affected font/cluster tests plus canonical viewer build and owner retest.
