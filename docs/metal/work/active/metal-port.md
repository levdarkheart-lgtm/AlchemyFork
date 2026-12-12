# Historical port work — maintained entry point

The viewer is now maintained as the current native product. Work follows the
current request or selected [issue](../../../ISSUES.md), not the entire port.

- [Issue104](issue-104-behind-eye-lights.md) qualifies bounded behind-eye rejection from the [completed Main69883 profile](main-69883-profile-20261212.md). Review69889 passes build, CPU/GPU output and application checks; owner scene and matched cost remain pending. Broader optimizations remain separate.
- [Current HDR headroom repair #92](issue-92-edr-headroom.md): qualified69835 published to main; issue closed by owner direction.
- [Current Object tab divider repair #94](issue-94-object-tab-divider.md).
- [Issue46 Home-first GPU audit history](issue-46-apple-gpu-efficiency.md).
- [Issue #101 high-shadow forward PBR alpha](issue-101-forward-alpha-probes.md).
- [Issue #102 selected upstream viewer fixes](issue-102-upstream-dec10.md).
- [Issue #103 People icon publication investigation](issue-103-people-icons.md).

- [Approved fixes and remaining warnings #34](issue-34-warning-diagnostics.md).
- [Accepted capability reconciliation #28](issue-28-capability-map.md).
- [Accepted shutdown investigation #23](issue-23-viewer-background-exit.md).
- [Current task ledger](../../../maintenance/WORK.md).
- [Current observed state](../../state/CURRENT.md).
- [Preserved pre-transition ledger](../archive/metal-port-pre-maintenance-transition-20261129.md).
- [Historical knowledge index](../../../maintenance/ARCHIVE.md).

A bounded candidate never implies product completion.
Do not mark feature parity from build/test success alone.

The authoritative pushed native checkpoint isfa12e198ba992ebfbbf43f8577f51e214c0a61f6.
Its original ledger and acceptance records remain in Git; current maintenance
continues from that full viewer tree, never an older incomplete remote baseline.
