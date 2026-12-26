# Rezium Viewer for Apple silicon

[Issue 187](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/187) tracks the new product name and the first icon proposal, a rezzing metallic cube. The repository was subsequently renamed to `ReziumViewer` under [issue 189](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/189).

## Scope

- The macOS application, executable, localized bundle name, permission messages and default build channel use Rezium Viewer. The review app has a separate identifier and private URL schemes. Only an explicit release channel claims the standard Second Life handlers.
- The default login panel, About panels, translated product names, skin assets, packaging, help links and README use the new identity. The Mac icon has ten representations. The 22-pixel skin resource retains its compatibility name.
- Keep the existing AlchemyNext profile, log names, startup markers, preference keys, build target names, upstream attribution and feedback recipient disclosures. The old and new builds share settings and must run separately. No installation or profile migration is required.
- The local review app includes the pending issue 186 work. The separate branding branch based on `main` excludes that work. The two branding commits have matching binary-aware patch IDs.

## Checks

The branding tests cover translated names, shared login and About artwork, and sibling viewer detection. The Python suite ran 314 tests with one optional retained recording skipped. The harness and strict graphics checks passed. A local metadata check exercised six channel names and confirmed URL isolation.

The Release review app was built from bb5f5503d2e80d9224eea091755702bdef5736f9 with channel Rezium Viewer. The isolated branding commit is dca55e47da863a99c13440eff676b1315bb6c03b on ae841264493a9c3fe16df0a988e6f0a928d2c04f. Only the combined build was launched.

Version and face-area CTests passed. The staged app passed 30 source asset checks, deep signature verification and ARM64 inspection of 346 Mach-O slices. The prior viewer quit normally. Build 26.4.0.70341 reached login with PNJ2K 0.3.0 and native Metal presentation. The startup log had the same prior-duration and missing crash settings warnings as the preceding review build. No new UI parsing warnings appeared at login.

## Documentation

The current guides, contributor instructions and GitHub forms use Rezium Viewer
for the product and `ReziumViewer` for the repository. The README explains the
shared profile. The package guide distinguishes the preview and review channels.
References to upstream Alchemy, prior build names, license notices, setting keys,
diagnostic variables, file paths and target names retain their original meaning.

The documentation changes apply to both local review branches. The documentation
harness, local link and YAML checks, shell syntax and whitespace checks passed.
The tooling suite ran 314 tests with one optional recording skipped. The updated
verification tool’s usage example quotes the app path. Its ARM64 check passed
on the existing review app. This documentation pass required no viewer rebuild.

## Integration scope

The owner authorized merging the Rezium Viewer rebrand and documentation
into `main` on 26 December 2026. The approved scope includes the branding
from `dca55e47da` and documentation from `a8cafef114`. Their patches match
the corresponding changes on the combined review branch. Issue 186 remains
separate. No release, repository rename or installation change is included.
