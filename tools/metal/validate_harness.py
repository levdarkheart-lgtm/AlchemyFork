#!/usr/bin/env python3
"""Validate repo-local Codex harness structure and critical metadata, not the renderer."""
import argparse
import csv
import hashlib
import json
import re
import subprocess
import sys
from datetime import date
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
MAINTAINED_GUIDES = [
    "README.md", "CONTRIBUTING.md", "AGENTS.md", "CLAUDE.md",
    "doc/BUILD.md", "doc/TESTING.md", "doc/ARCHITECTURE.md",
    "docs/RELEASING.md", "docs/DIAGNOSTICS.md", "docs/QUALITY.md", "docs/ISSUES.md",
    "docs/maintenance/INVENTORY.md", "docs/maintenance/ARCHIVE.md",
    "docs/maintenance/WORK.md", "docs/maintenance/TRANSITION.md",
    "docs/maintenance/QUALITY_TRIAGE.md", "docs/maintenance/LOCAL_TOOLS.md",
    "docs/maintenance/LOCAL_EVIDENCE.md", "docs/metal/DEPENDENCIES.md",
    "docs/metal/state/CURRENT.md",
]
SKILLS = ["agent-continuity", "metal-port", "gpu-validation", "original-viewer-reference",
          "viewer-session", "viewer-diagnostics", "metal-capture", "visual-regression",
          "viewer-build", "upstream-intake"]
MANDATORY = MAINTAINED_GUIDES + [
    "docs/metal/PRODUCT.md", "docs/metal/VALIDATION.md", "docs/metal/PERFORMANCE.md",
    "docs/metal/POST_PORT_DEFECTS.md", "docs/metal/feature-matrix.csv",
    "docs/metal/release-invariants.json", "docs/metal/benchmarks/scenarios.json",
    "docs/maintenance/baseline.json", "docs/maintenance/open-defects.json",
    "docs/maintenance/HISTORY_IDENTITIES.json",
    ".github/workflows/metal-harness.yml", ".github/workflows/native-pr.yml",
    "tools/metal/build.sh", "tools/metal/doctor.sh", "tools/metal/verify_app.sh",
    "tools/metal/audit_gl.py", "tools/metal/perf_compare.py", "tools/metal/trace_submissions.py",
    "tools/quality/analyze.py", "tools/quality/scope.json", "tools/quality/baseline.json",
] + [f".agents/skills/{name}/SKILL.md" for name in SKILLS]
VALID_STATES = {"unverified", "verified", "failed", "blocked", "not_applicable", "waived_by_owner"}
LIVE_DOCUMENTS = MAINTAINED_GUIDES + [
    "docs/metal/README.md", "docs/metal/PRODUCT.md", "docs/metal/VALIDATION.md",
    "docs/metal/PERFORMANCE.md", "docs/metal/OPERATING_MODEL.md", "docs/metal/START_CODEX.md",
    "docs/metal/POST_PORT_DEFECTS.md", "docs/metal/work/archive/INDEX.md",
    "docs/metal/state/archive/INDEX.md",
] + [f".agents/skills/{name}/SKILL.md" for name in SKILLS]
REQUIRED_INVARIANTS = {
    "independent-arm64-macos-build",
    "native-metal-no-translation-or-gl",
    "alchemy-feature-retention",
    "measured-quality-equivalent-performance",
    "stability-and-independent-review",
    "reproducible-distinct-open-source-release",
    "no-premature-completion",
}
REPO_PATH_RE = re.compile(
    r"(?<![A-Za-z0-9_.-])"
    r"((?:tools/metal|tools/quality|docs/metal|\.agents|benchmarks)"
    r"(?:/[A-Za-z0-9_.-]+)+|(?:docs|doc)(?:/[A-Za-z0-9_.-]+)*\.(?:md|json|csv))"
)
SCRIPT_PATH_RE = re.compile(
    r"(?<![A-Za-z0-9_.-])(tools/(?:metal|quality)/[A-Za-z0-9_.-]+\.(?:sh|py))"
)
MARKDOWN_LINK_RE = re.compile(r"!?\[[^\]]*\]\(([^)]+)\)")
EXTERNAL_URL_RE = re.compile(r"https?://[^\s<>()]+")
WORK_STATES = {"todo", "doing", "blocked", "deferred", "complete"}
DEFECT_DOCUMENT = "docs/metal/POST_PORT_DEFECTS.md"
DEFECT_HEADING_RE = re.compile(r"^## (PPD-\d{3}) — (.+)$", re.MULTILINE)
DEFECT_STATES = {"open", "investigating", "ready_for_owner", "verified",
                 "deferred", "dismissed", "duplicate"}


def defect_history(root: Path):
    """Read only this checkout's available registry history, never a parent repo."""
    if root.resolve() != ROOT.resolve() or not (root / ".git").exists():
        return []
    def read(*args):
        return subprocess.run(["git", "-C", str(root), *args],
                              capture_output=True, text=True, check=False)
    try:
        top = read("rev-parse", "--show-toplevel")
        if top.returncode or Path(top.stdout.strip()).resolve() != root.resolve():
            return []
        versions = [read("show", f"{revision}:{DEFECT_DOCUMENT}")
                    for revision in ("HEAD", "HEAD^")]
        return [version.stdout for version in versions if version.returncode == 0]
    except OSError:
        return []


def validate_post_port_defects(root: Path, release: bool = False, baseline_text=None):
    """Keep defect identities and owner-confirmed closure in one maintained register."""
    document = root / DEFECT_DOCUMENT
    if not document.is_file():
        return [f"Missing post-port defect register: {DEFECT_DOCUMENT}"]
    text = document.read_text(encoding="utf-8")
    errors = []
    headings = list(DEFECT_HEADING_RE.finditer(text))
    ids = [match.group(1) for match in headings]
    counter = re.findall(r"^<!-- next-defect-id: PPD-(\d{3}) -->$", text, re.MULTILINE)
    if len(counter) != 1 or int(counter[0]) < 1:
        errors.append("Defect register requires one valid next-defect-id counter")
    elif ids != [f"PPD-{n:03d}" for n in range(1, int(counter[0]))]:
        errors.append("Defect IDs must be unique, ordered and contiguous through next-defect-id minus one")
    baselines = defect_history(root) if baseline_text is None else [baseline_text]
    for baseline in baselines:
        removed = {m.group(1) for m in DEFECT_HEADING_RE.finditer(baseline)} - set(ids)
        if removed:
            errors.append("Removed historical defect IDs: " + ", ".join(sorted(removed)))
    required = {"Status", "Confirmation", "Owner", "Discovered", "Original reference",
                "Evidence", "Next action", "Verification", "Owner verification", "Push approval"}
    enums = {"Status": DEFECT_STATES,
             "Confirmation": {"reported", "reproduced", "source_confirmed"},
             "Owner verification": {"pending", "passed", "failed"},
             "Push approval": {"not_granted", "granted"}}
    def substantive(value):
        value = re.sub(r"[\s_]+", " ", value).strip()
        return bool(value) and not re.match(
            r"^(?:pending|not run|not verified|unverified|unknown|none|n/?a|todo|tbd)(?:$|[\s.!:;-])", value, re.I)
    duplicates = {}
    for index, heading in enumerate(headings):
        defect_id = heading.group(1)
        if not heading.group(2).strip():
            errors.append(f"Empty title for {defect_id}")
        end = headings[index + 1].start() if index + 1 < len(headings) else len(text)
        pairs = re.findall(r"^- ([A-Za-z][A-Za-z ]*):[ \t]*(.*)$",
                           text[heading.end():end], re.MULTILINE)
        fields = dict(pairs)
        if len(fields) != len(pairs):
            errors.append(f"Duplicate field key in {defect_id}")
        for field in sorted(required):
            if not fields.get(field, "").strip():
                errors.append(f"Missing/empty {field} required for {defect_id}")
        fields = {key: value.strip() for key, value in fields.items()}
        for field, values in enums.items():
            if fields.get(field) not in values:
                errors.append(f"Invalid {field} for {defect_id}: {fields.get(field)}")
        discovered = fields.get("Discovered", "")
        try:
            if not re.fullmatch(r"\d{4}-\d{2}-\d{2}", discovered):
                raise ValueError
            date.fromisoformat(discovered)
        except ValueError:
            errors.append(f"Invalid Discovered date for {defect_id}: {discovered}")
        citations = MARKDOWN_LINK_RE.findall(fields.get("Evidence", ""))
        if not citations:
            errors.append(f"Evidence must contain a Markdown citation for {defect_id}")
        for citation in citations:
            target = citation.strip().removeprefix("<").removesuffix(">")
            if target.startswith(("http://", "https://")):
                continue
            path, separator, anchor = target.partition("#")
            if not path and not anchor:
                errors.append(f"Empty evidence target for {defect_id}")
                continue
            try:
                relative = (document.parent / path).resolve().relative_to(root.resolve()) if path else document.relative_to(root)
            except ValueError:
                errors.append(f"Evidence escapes repository for {defect_id}: {target}")
                continue
            evidence = relative.as_posix() + (f"#{anchor}" if separator else "")
            errors.extend(validate_evidence_reference(root, evidence, defect_id))
        if fields.get("Confirmation") == "source_confirmed" and not substantive(fields.get("Original reference", "")):
            errors.append(f"Source-confirmed {defect_id} requires a substantive Original reference")
        status = fields.get("Status")
        if status == "verified" and (fields.get("Confirmation") == "reported" or
                not substantive(fields.get("Verification", "")) or fields.get("Owner verification") != "passed"):
            errors.append(f"Verified {defect_id} requires confirmed evidence, substantive Verification and passed Owner verification")
        if status in {"dismissed", "deferred"} and not substantive(fields.get("Resolution", "")):
            errors.append(f"{status} {defect_id} requires a substantive Resolution")
        if status == "duplicate" and (fields.get("Duplicate of") not in ids or fields.get("Duplicate of") == defect_id):
            errors.append(f"Invalid Duplicate of for {defect_id}")
        elif status == "duplicate":
            duplicates[defect_id] = fields["Duplicate of"]
        if release and status in {"open", "investigating", "ready_for_owner", "deferred"}:
            errors.append(f"Release has unresolved defect {defect_id}: {status}")
    for defect_id in duplicates:
        seen, target = set(), defect_id
        while target in duplicates:
            if target in seen:
                errors.append(f"Duplicate cycle from {defect_id}")
                break
            seen.add(target)
            target = duplicates[target]
    return errors


def markdown_anchors(text: str):
    """Return GitHub-style anchors for Markdown headings, including duplicates."""
    anchors = set()
    occurrences = {}
    for line in text.splitlines():
        match = re.match(r"^#{1,6}\s+(.+?)\s*#*\s*$", line)
        if not match:
            continue
        slug = match.group(1).strip().lower()
        slug = re.sub(r"[^\w\s-]", "", slug)
        slug = re.sub(r"\s+", "-", slug)
        count = occurrences.get(slug, 0)
        occurrences[slug] = count + 1
        anchors.add(slug if count == 0 else f"{slug}-{count}")
    return anchors


def validate_evidence_reference(root: Path, evidence: str, context: str):
    """Validate a repository-local evidence path and optional Markdown anchor."""
    if not evidence or evidence.startswith(("http://", "https://")):
        return []
    relative, separator, anchor = evidence.partition("#")
    target = root / relative
    if not target.is_file():
        return [f"Missing evidence path for {context}: {relative}"]
    if separator and anchor:
        if target.suffix.lower() != ".md":
            return [f"Evidence anchor targets non-Markdown file for {context}: {evidence}"]
        if anchor not in markdown_anchors(target.read_text(encoding="utf-8")):
            return [f"Stale evidence anchor for {context}: {evidence}"]
    return []


def milestone_states(text: str):
    states = {}
    for line in text.splitlines():
        if not line.startswith("|"):
            continue
        cells = [cell.strip() for cell in line.strip("|").split("|")]
        if not cells:
            continue
        match = re.match(r"(M-\d{3})", cells[0])
        state = next((cell for cell in cells[1:] if cell in WORK_STATES), None)
        if match and state:
            states[match.group(1)] = state
    return states


def validate_live_references(root: Path, documents=LIVE_DOCUMENTS):
    """Validate local links and repository command paths in live instructions."""
    errors = []
    for relative in documents:
        document = root / relative
        if not document.is_file():
            errors.append(f"Live document missing: {relative}")
            continue
        content = document.read_text(encoding="utf-8")
        for match in MARKDOWN_LINK_RE.finditer(content):
            target = match.group(1).strip()
            if target.startswith("<") and target.endswith(">"):
                target = target[1:-1]
            if target.startswith(("http://", "https://", "mailto:", "#")):
                continue
            target = target.split("#", 1)[0]
            if not target:
                continue
            if not (document.parent / target).resolve().exists():
                errors.append(f"Stale Markdown link in {relative}: {target}")
        # Remote evidence paths are not commands/files in this checkout.
        # Keep link labels and adjacent local references subject to validation.
        local_content = EXTERNAL_URL_RE.sub("", content)
        for match in REPO_PATH_RE.finditer(local_content):
            target = match.group(1)
            candidate = ((document.parent / target).resolve()
                         if target.startswith("benchmarks/")
                         else root / target)
            if not candidate.exists():
                errors.append(f"Stale repository path in {relative}: {target}")
        for match in SCRIPT_PATH_RE.finditer(local_content):
            target = match.group(1)
            script = root / target
            if script.exists() and script.stat().st_mode & 0o111 == 0:
                errors.append(f"Referenced command is not executable: {target}")
    return errors


def validate_archive_links(root: Path, documents=None):
    """Check relocated guide links without enforcing their superseded commands."""
    if documents is None:
        documents = [path.relative_to(root).as_posix()
                     for path in (root / "docs/maintenance/archive").glob("*.md")]
        documents += ["docs/archive/upstream-build-20261129.md"]
    errors = []
    for relative in documents:
        document = root / relative
        if not document.is_file():
            errors.append(f"Missing archived guide: {relative}")
            continue
        for target in MARKDOWN_LINK_RE.findall(document.read_text()):
            target = target.strip().removeprefix("<").removesuffix(">")
            if target.startswith(("http://", "https://", "mailto:", "#")):
                continue
            path = target.split("#", 1)[0]
            if path and not (document.parent / path).resolve().exists():
                errors.append(f"Stale archived guide link in {relative}: {target}")
    return errors


def validate_current_documents(root: Path):
    """Keep task recovery compact without imposing an automatic product agenda."""
    errors = []
    documents = {
        "docs/metal/state/CURRENT.md": (160, ["## Observed baseline", "## Validation", "## Next actions"]),
        "docs/maintenance/WORK.md": (180, ["## Scope", "## Work", "## Next actions"]),
    }
    identities = []
    for relative, (limit, headings) in documents.items():
        document = root / relative
        if not document.is_file():
            continue
        content = document.read_text(encoding="utf-8")
        if len(content.splitlines()) > limit:
            errors.append(f"{relative} exceeds the {limit}-line recovery limit")
        for heading in headings:
            if heading not in content:
                errors.append(f"{relative} missing recovery section: {heading}")
        match = re.search(r"\*\*Native baseline:\*\* `([0-9a-f]{40})`", content)
        if not match:
            errors.append(f"{relative} must identify the full native baseline commit")
        else:
            identities.append(match.group(1))
    if len(set(identities)) > 1:
        errors.append("Current state/ledger native baseline commits differ")
    baseline = root / "docs/maintenance/baseline.json"
    if baseline.exists():
        try:
            data = json.loads(baseline.read_text())
            for field in ("native_source", "previous_main"):
                if not re.fullmatch(r"[0-9a-f]{40}", data[field]):
                    errors.append(f"Invalid preserved source identity: {field}")
            if identities and any(value != data["native_source"] for value in identities):
                errors.append("Recovery documents differ from preserved native baseline")
            for field in ("native_tag", "previous_main_tag", "observed_date", "limitations"):
                if not data.get(field):
                    errors.append(f"Missing preserved baseline provenance: {field}")
        except (KeyError, TypeError, ValueError, OSError) as exc:
            errors.append(f"Invalid baseline provenance: {exc}")
    return errors


def validate_defect_index(root: Path):
    """The compact open-work index must retain register status and next action."""
    register = root / DEFECT_DOCUMENT
    index = root / "docs/maintenance/open-defects.json"
    if not register.exists() or not index.exists():
        return []
    text = register.read_text()
    headings = list(DEFECT_HEADING_RE.finditer(text))
    expected = []
    for i, heading in enumerate(headings):
        end = headings[i + 1].start() if i + 1 < len(headings) else len(text)
        fields = dict(re.findall(r"^- ([A-Za-z][A-Za-z ]*):[ \t]*(.*)$", text[heading.end():end], re.MULTILINE))
        if fields.get("Status") in {"open", "investigating", "ready_for_owner", "deferred"}:
            expected.append(dict(id=heading.group(1), title=heading.group(2),
                                 status=fields.get("Status"), next_action=fields.get("Next action")))
    try:
        actual = json.loads(index.read_text())
        if actual.get("source") != DEFECT_DOCUMENT or actual.get("defects") != expected:
            return ["Compact defect index is stale; run python3 tools/metal/issue_index.py"]
    except (TypeError, ValueError, OSError) as exc:
        return [f"Invalid compact defect index: {exc}"]
    return []


def validate_historical_identities(root: Path):
    """Check retained source identities without confusing archived text with policy."""
    manifest = root / "docs/maintenance/HISTORY_IDENTITIES.json"
    if not manifest.exists():
        return ["Missing preserved evidence identity manifest"]
    try:
        data = json.loads(manifest.read_text())
        source = data["source_commit"]
        if not re.fullmatch(r"[0-9a-f]{40}", source):
            return ["Historical evidence source requires a full commit SHA"]
        baseline = root / "docs/maintenance/baseline.json"
        if baseline.exists():
            metadata = json.loads(baseline.read_text())
            original_source = metadata.get("initial_native_source", metadata["native_source"])
            if original_source != source:
                return ["Historical evidence source differs from preserved baseline"]
        files = data["files"]
        paths = [entry["path"] for entry in files]
        if not files or len(set(paths)) != len(paths):
            return ["Historical evidence manifest is empty or has duplicate paths"]
        errors = []
        for entry in files:
            if not re.fullmatch(r"[0-9a-f]{64}", entry["sha256"]):
                errors.append(f"Invalid historical SHA256: {entry['path']}")
            path = Path(entry["path"])
            if path.is_absolute() or ".." in path.parts:
                errors.append(f"Historical evidence path escapes checkout: {path}")
        # Full clones verify every original byte against immutable Git history.
        # A shallow clone still validates metadata; it cannot claim this proof.
        if root.resolve() == ROOT.resolve() and (root / ".git").exists():
            proc = subprocess.run(["git", "-C", str(root), "cat-file", "-e", source + "^{commit}"], capture_output=True)
            if proc.returncode == 0:
                retained = subprocess.check_output(["git", "-C", str(root), "ls-tree", "-r", "--name-only", source, "docs/metal"], text=True).splitlines()
                retained = {path for path in retained if Path(path).suffix in {".md", ".csv", ".json"}}
                if set(paths) != retained:
                    errors.append("Historical evidence manifest changed the preserved source inventory")
                specs = [source + ":" + entry["path"] for entry in files]
                proc = subprocess.run(["git", "-C", str(root), "cat-file", "--batch"],
                                      input=("\n".join(specs) + "\n").encode(), capture_output=True, check=False)
                cursor = 0
                for entry in files:
                    end = proc.stdout.find(b"\n", cursor)
                    header = proc.stdout[cursor:end].split()
                    if len(header) != 3 or header[1] != b"blob":
                        errors.append(f"Historical source object unavailable: {entry['path']}")
                        break
                    size = int(header[2]); cursor = end + 1
                    content = proc.stdout[cursor:cursor + size]; cursor += size + 1
                    if hashlib.sha256(content).hexdigest() != entry["sha256"]:
                        errors.append(f"Historical evidence identity differs: {entry['path']}")
        return errors
    except (KeyError, TypeError, ValueError, OSError) as exc:
        return [f"Invalid historical evidence manifest: {exc}"]


def validate_quality_baseline(root: Path):
    """Portable baseline integrity checks; this does not execute native analysis."""
    baseline = root / "tools/quality/baseline.json"
    scope_path = root / "tools/quality/scope.json"
    checks = root / ".clang-tidy"
    if not all(path.is_file() for path in (baseline, scope_path, checks)):
        return []  # Missing maintained files are reported by MANDATORY.
    try:
        data = json.loads(baseline.read_text())
        scope = json.loads(scope_path.read_text())
        errors = []
        if data.get("version") != 1 or data.get("scope") != "initial":
            errors.append("Quality baseline requires version1 initial-scope receipt")
        for field, path in (("config_sha256", checks), ("scope_sha256", scope_path)):
            if data.get(field) != hashlib.sha256(path.read_bytes()).hexdigest():
                errors.append(f"Quality baseline stale: {field}; run/review native analysis")
        for field in ("source_commit", "source_tree"):
            if not re.fullmatch(r"[0-9a-f]{40}", data.get(field, "")):
                errors.append(f"Quality baseline missing exact {field}")
        if not re.search(rf"LLVM version {scope['llvm_major']}\.", data.get("tool_version", "")):
            errors.append("Quality baseline tool version differs from configured LLVM major")
        paths = data.get("selected_paths", [])
        units = data.get("units", [])
        if not paths or paths != sorted(set(paths)) or data.get("selected") != len(paths):
            errors.append("Quality baseline selected coverage is empty/inconsistent")
        if (data.get("analyzed") != len(paths) or data.get("failures") != [] or
                data.get("source_dirty") != [] or sorted(unit["path"] for unit in units) != paths or
                any(unit.get("errors") != [] for unit in units)):
            errors.append("Quality baseline requires complete clean-source coverage without parse failures")
        if not set(scope["files"]).issubset(paths):
            errors.append("Quality baseline omits required source files")
        for finding in data.get("findings", []):
            if (not re.fullmatch(r"[0-9a-f]{64}", finding.get("fingerprint", "")) or
                    not finding.get("path", "").startswith("indra/") or
                    not finding.get("check") or not finding.get("message") or
                    not isinstance(finding.get("line"), int) or finding["line"] < 1):
                errors.append("Quality baseline has invalid finding identity")
        return errors
    except (OSError, ValueError, KeyError, TypeError) as exc:
        return [f"Invalid quality baseline: {exc}"]


def validate_release_invariants(root: Path, required_ids=REQUIRED_INVARIANTS):
    """Validate declarative coverage of the immutable product/release contract."""
    contract_path = root / "docs/metal/release-invariants.json"
    if not contract_path.is_file():
        return []
    errors = []
    try:
        contract = json.loads(contract_path.read_text(encoding="utf-8"))
        if contract.get("version") != 1:
            errors.append("release-invariants.json version must be 1")
        source_path = root / contract["source"]
        source = source_path.read_text(encoding="utf-8")
        invariants = contract["invariants"]
    except (KeyError, TypeError, ValueError, OSError, json.JSONDecodeError) as exc:
        return [f"Invalid release-invariants.json: {exc}"]
    ids = [item.get("id") for item in invariants if isinstance(item, dict)]
    missing = set(required_ids) - set(ids)
    if missing:
        errors.append(
            "Missing required release invariants: " + ", ".join(sorted(missing))
        )
    if len(ids) != len(set(ids)):
        errors.append("Duplicate release invariant ID")
    for item in invariants:
        invariant_id = item.get("id", "<missing>")
        for pattern in item.get("source_patterns", []):
            if not re.search(pattern, source, re.IGNORECASE | re.DOTALL):
                errors.append(
                    f"Product source no longer covers {invariant_id}: {pattern}"
                )
        coverage = item.get("coverage", {})
        if not coverage:
            errors.append(f"Release invariant has no coverage documents: {invariant_id}")
        for relative, patterns in coverage.items():
            path = root / relative
            if not path.is_file():
                errors.append(
                    f"Release invariant {invariant_id} references missing {relative}"
                )
                continue
            text = path.read_text(encoding="utf-8")
            for pattern in patterns:
                if not re.search(pattern, text, re.IGNORECASE | re.DOTALL):
                    errors.append(
                        f"Invariant coverage missing in {relative} for "
                        f"{invariant_id}: {pattern}"
                    )
    return errors


def validate(root: Path, release: bool = False):
    errors = []
    for path in MANDATORY:
        p = root / path
        if not p.is_file():
            errors.append(f"Missing: {path}")
        elif not p.read_text(encoding="utf-8").strip():
            errors.append(f"Empty: {path}")
    for name in SKILLS:
        p = root / ".agents/skills" / name / "SKILL.md"
        if not p.exists():
            continue
        content = p.read_text(encoding="utf-8")
        if not re.match(r"\A---\nname: [a-z0-9-]+\ndescription: .+\n---\n", content):
            errors.append(f"Invalid skill frontmatter: {p.relative_to(root)}")
    matrix = root / "docs/metal/feature-matrix.csv"
    if matrix.exists():
        with matrix.open(newline="", encoding="utf-8") as f:
            reader = csv.DictReader(f)
            required = {"id", "area", "scenario", "critical", "reference", "metal", "evidence", "notes"}
            if not required.issubset(reader.fieldnames or []):
                errors.append("feature-matrix.csv schema is incomplete")
            else:
                seen = set()
                for n, row in enumerate(reader, 2):
                    if not row["id"] or row["id"] in seen:
                        errors.append(f"Invalid/duplicate feature-matrix ID at row {n}")
                    seen.add(row["id"])
                    if row["reference"] not in VALID_STATES or row["metal"] not in VALID_STATES:
                        errors.append(f"Invalid feature-matrix state at row {n}")
                    if row["critical"] not in {"yes", "no"}:
                        errors.append(f"Invalid critical flag at row {n}")
                    if (row["metal"] == "verified" or row["reference"] == "verified") and not row["evidence"]:
                        errors.append(f"Missing evidence for verified feature at row {n}")
                    errors.extend(validate_evidence_reference(
                        root, row["evidence"],
                        f"feature-matrix row {n} ({row['id']})"))
                    if release and row["critical"] == "yes" and (row["metal"] != "verified" or row["reference"] != "verified"):
                        errors.append(f"Release feature unverified at row {n}: {row['id']}")
    spec = root / "docs/metal/benchmarks/scenarios.json"
    if spec.exists():
        try:
            obj = json.loads(spec.read_text(encoding="utf-8"))
            scenes = [s["id"] for s in obj["scenarios"]]
            if len(scenes) < 4 or len(scenes) != len(set(scenes)):
                errors.append("Benchmark scene contract requires >=4 unique scenario IDs")
            if obj["minimum_frames_per_variant"] < 100:
                errors.append("Benchmark frame count too low")
        except (KeyError, TypeError, ValueError, json.JSONDecodeError) as e:
            errors.append(f"Invalid benchmark specification: {e}")
    errors.extend(validate_live_references(root))
    errors.extend(validate_archive_links(root))
    errors.extend(validate_current_documents(root))
    errors.extend(validate_defect_index(root))
    errors.extend(validate_historical_identities(root))
    errors.extend(validate_quality_baseline(root))
    errors.extend(validate_release_invariants(root))
    errors.extend(validate_post_port_defects(root, release=release))
    return errors


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--release", action="store_true", help="fail if critical feature parity is not verified")
    args = parser.parse_args()
    failures = validate(ROOT, release=args.release)
    for item in failures:
        print("ERROR:", item, file=sys.stderr)
    if failures:
        sys.exit(1)
    print(f"Harness structure and metadata validated ({len(MANDATORY)} required files).")
