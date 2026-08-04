from __future__ import annotations

import copy
import json
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance.registry import Registry, validate_registry
import check_agent_assets
import check_agent_command_freshness
import check_agent_memory
import check_agent_references
import check_agent_routes
import check_agent_skill_format
import check_agent_tool_neutrality
from check_atomic_issue import check_text as check_issue_text
from check_pr_writeback import check_text as check_pr_text

FULL_SKILL = """---
name: {name}
description: Test Skill.
---

# {name}

## Purpose
Purpose.

## When to use
When.

## Inputs
Inputs.

## Outputs
Outputs.

## Steps
1. Step.

## Validation
Validation.

## GitHub write-back
Write back.

## Forbidden
Forbidden.

## Stop conditions
Stop.
"""

REDIRECT_SKILL = """---
name: legacy
description: Compatibility redirect.
replaced_by: code-review
---

# legacy

## Purpose
Compatibility.

## Redirect
Use code-review.

## Forbidden
No independent logic.
"""

VALID_ISSUE = """# Test

## 目标
One goal.

## 允许修改范围
- a

## 禁止修改范围
- b

## 验收标准
- pass

- Classification: atomic-task
- Claimability: claimable
- Route ID: review.pr
- Validation profile: review
- Owner Gate: not-required
- Next action: claim
"""

VALID_PR = """Closes #1

## 范围
One scope.

## 不做范围
None.

## 变更文件
- a

## 验证证据
- Profile: review
- Base / Head: a / b
- Result: PASS
- Classification: n/a
- Evidence / Limitation: test

## Owner Gate
- status: not-required
"""


def valid_registry() -> dict:
    return {
        "schema_version": 2,
        "name": "test",
        "authority": {
            "root_contract": "AGENTS.md",
            "human_index": ".agents/README.md",
            "task_source": "GitHub Issue / Pull Request",
            "product_entry": "docs/README.md",
            "machine_facts": ["src/"],
        },
        "status_values": ["active", "restricted", "manual-only", "redirected", "retired", "needs-review"],
        "rules": [{"id": "git-review", "path": ".agents/rules/git-review.md", "status": "active", "owner": "owner", "risk": "high"}],
        "cross_cutting_rules": [],
        "skills": [
            {"id": "atomic-task-gate", "path": ".agents/skills/atomic-task-gate/SKILL.md", "status": "active", "category": "core", "risk": "high", "owner_gate": False},
            {"id": "code-review", "path": ".agents/skills/code-review/SKILL.md", "status": "active", "category": "core", "risk": "high", "owner_gate": False},
            {"id": "legacy", "path": ".agents/skills/legacy/SKILL.md", "status": "redirected", "category": "compatibility", "risk": "low", "owner_gate": False, "replaced_by": "code-review"},
        ],
        "memory_layers": [{"id": "shared-memory", "path": ".agents/memory/README.md", "status": "active", "canonical": False, "authoritative_over": ["private"], "subordinate_to": ["AGENTS.md"]}],
        "validation_profiles": [{"id": "review", "canonical_source": "PR", "required_checks": ["review"]}],
        "task_routes": [{"id": "review.pr", "rules": ["git-review"], "skills": ["code-review"], "semantic_sources": ["Issue"], "machine_sources": ["diff"], "validation_profile": "review", "stop_conditions": ["missing diff"]}],
        "adapters": [{"id": "adapter-manifest", "path": ".agents/adapters/manifest.json", "status": "active", "canonical": False, "required": True}],
        "external_assets": [{"id": "external-snapshot", "path": ".agents/external/external.md", "status": "manual-only", "canonical": False}],
        "governance_policies": {
            "required_routes": ["review.pr"],
            "writable_routes": [],
            "writable_route_required_skills": ["atomic-task-gate", "branch-lifecycle", "validation", "git-commit", "pr"],
            "implementation_routes": [],
            "implementation_required_skills": ["coding"],
            "exact_route_skills": {"review.pr": ["code-review"]},
            "required_route_skills": {},
            "deprecated_references": [
                {"id": "old-root", "pattern": "docs/05-ai-project-os", "allowed_paths": [".github/documentation-restructuring/**"]},
                {"id": "legacy-skill", "pattern": "legacy", "allowed_paths": [".agents/skills/legacy/SKILL.md"]},
            ],
            "memory": {"max_summary_lines": 150, "topic_metadata_fields": ["lifecycle", "source_type", "source_ref", "reviewed_on"]},
        },
    }


class Fixture:
    def __init__(self) -> None:
        self._temp = tempfile.TemporaryDirectory()
        self.root = Path(self._temp.name)
        self.registry = valid_registry()
        self._populate()

    def close(self) -> None:
        self._temp.cleanup()

    def write(self, path: str, text: str = "x\n") -> None:
        target = self.root / path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(text, encoding="utf-8")

    def save_registry(self) -> None:
        self.write(".agents/registry.json", json.dumps(self.registry, ensure_ascii=False, indent=2) + "\n")

    def _populate(self) -> None:
        for path in (
            "AGENTS.md", ".agents/README.md", ".agents/memory/README.md",
            ".agents/templates/issue-intake.md", ".agents/templates/atomic-task-plan.md",
            ".agents/templates/review-evidence.md", ".agents/external/external-skill-references.md",
            "tools/ai-governance/check_agent_assets.py", "tools/ai-governance/check_atomic_issue.py",
            "tools/ai-governance/check_pr_writeback.py", "tools/ai-governance/check_text_encoding.py",
        ):
            self.write(path)
        self.write(".agents/templates/PR_TEMPLATE.md", VALID_PR)
        self.write(".agents/rules/git-review.md", "# Rule\n")
        self.write(".agents/skills/atomic-task-gate/SKILL.md", FULL_SKILL.format(name="atomic-task-gate"))
        self.write(".agents/skills/code-review/SKILL.md", FULL_SKILL.format(name="code-review"))
        self.write(".agents/skills/legacy/SKILL.md", REDIRECT_SKILL)
        self.write(".agents/adapters/manifest.json", '{"canonical": false}\n')
        self.write(".agents/external/external.md", "snapshot\n")
        self.write(".agents/memory/MEMORY.md", "# Memory\n")
        self.write(".agents/memory/index.md", "# Index\n")
        self.write(".agents/memory/topics/topic.md", "# Topic\n\n> lifecycle: active-derived\n> source_type: test\n> source_ref: #1\n> reviewed_on: 2026-08-04\n\nText.\n")
        self.save_registry()


class GovernanceTests(unittest.TestCase):
    def setUp(self) -> None:
        self.fx = Fixture()

    def tearDown(self) -> None:
        self.fx.close()

    @staticmethod
    def codes(reporter) -> set[str]:
        return {item.code for item in reporter.items}

    def test_positive_registry_format_routes_and_memory(self) -> None:
        self.assertEqual(len(validate_registry(Registry.load(self.fx.root))), 0)
        self.assertEqual(check_agent_skill_format.check(self.fx.root).error_count, 0)
        self.assertEqual(check_agent_routes.check(self.fx.root).error_count, 0)
        self.assertEqual(check_agent_memory.check(self.fx.root).error_count, 0)

    def test_duplicate_skill_id_fails(self) -> None:
        self.fx.registry["skills"].append(copy.deepcopy(self.fx.registry["skills"][0]))
        self.fx.save_registry()
        self.assertIn("R006", self.codes(check_agent_assets.check(self.fx.root)))

    def test_bad_redirect_fails(self) -> None:
        self.fx.registry["skills"][2]["replaced_by"] = "missing"
        self.fx.save_registry()
        self.assertIn("R019", self.codes(check_agent_assets.check(self.fx.root)))

    def test_missing_registered_asset_fails(self) -> None:
        (self.fx.root / ".agents/skills/code-review/SKILL.md").unlink()
        self.assertTrue({"R015", "A006"} & self.codes(check_agent_assets.check(self.fx.root)))

    def test_route_profile_and_exact_skill_fail(self) -> None:
        route = self.fx.registry["task_routes"][0]
        route["validation_profile"] = "missing"
        route["skills"] = ["atomic-task-gate"]
        self.fx.save_registry()
        codes = self.codes(check_agent_routes.check(self.fx.root)) | self.codes(check_agent_assets.check(self.fx.root))
        self.assertIn("R037", codes)
        self.assertIn("T004", codes)

    def test_deprecated_reference_fails_outside_allowlist(self) -> None:
        self.fx.write(".agents/commands/old.md", "Use docs/05-ai-project-os now.\n")
        self.assertIn("F001", self.codes(check_agent_references.check(self.fx.root)))

    def test_redirect_reference_in_command_fails(self) -> None:
        self.fx.write(".agents/commands/review.md", "Call legacy.\n")
        self.assertIn("C001", self.codes(check_agent_command_freshness.check(self.fx.root)))

    def test_skill_missing_section_fails(self) -> None:
        path = self.fx.root / ".agents/skills/code-review/SKILL.md"
        path.write_text(FULL_SKILL.format(name="code-review").replace("## Stop conditions\nStop.\n", ""), encoding="utf-8")
        self.assertIn("S004", self.codes(check_agent_skill_format.check(self.fx.root)))

    def test_tool_specific_front_matter_fails(self) -> None:
        path = self.fx.root / ".agents/skills/code-review/SKILL.md"
        path.write_text(FULL_SKILL.format(name="code-review").replace("description: Test Skill.", "description: Test Skill.\nmode: subagent"), encoding="utf-8")
        self.assertIn("N001", self.codes(check_agent_tool_neutrality.check(self.fx.root)))

    def test_memory_missing_metadata_and_sensitive_path_fail(self) -> None:
        self.fx.write(".agents/memory/topics/bad.md", "# Bad\n\nC:\\Users\\alice\\token.txt\n")
        codes = self.codes(check_agent_memory.check(self.fx.root))
        self.assertIn("M008", codes)
        self.assertIn("M004", codes)

    def test_issue_positive_and_non_atomic_claim_negative(self) -> None:
        self.assertEqual(check_issue_text(VALID_ISSUE).error_count, 0)
        bad = VALID_ISSUE.replace("Classification: atomic-task", "Classification: parent")
        self.assertIn("G012", self.codes(check_issue_text(bad)))

    def test_pr_positive_and_placeholder_negative(self) -> None:
        registry = Registry.load(self.fx.root)
        self.assertEqual(check_pr_text(VALID_PR, registry=registry, profile_id="review", template_mode=False, source="pr.md").error_count, 0)
        bad = VALID_PR.replace("Evidence / Limitation: test", "Evidence / Limitation: <TBD>")
        self.assertIn("P008", self.codes(check_pr_text(bad, registry=registry, profile_id="review", template_mode=False, source="pr.md")))

    def test_adapter_must_be_noncanonical(self) -> None:
        self.fx.registry["adapters"][0]["canonical"] = True
        self.fx.save_registry()
        self.assertIn("R041", self.codes(check_agent_assets.check(self.fx.root)))

    def test_invalid_registry_types_fail_without_crash(self) -> None:
        self.fx.registry["status_values"] = [{"bad": True}]
        self.fx.registry["rules"][0]["path"] = None
        self.fx.save_registry()
        self.assertGreater(check_agent_assets.check(self.fx.root).error_count, 0)

    def test_platform_wrappers_delegate_to_one_sync_implementation(self) -> None:
        repo_root = ROOT.parents[1]
        sh = repo_root / ".agents/scripts/sync-agent-assets.sh"
        ps1 = repo_root / ".agents/scripts/sync-agent-assets.ps1"
        if not sh.is_file() or not ps1.is_file():
            self.skipTest("adapter wrappers are not present in synthetic fixture checkout")
        sh_text = sh.read_text(encoding="utf-8")
        ps1_text = ps1.read_text(encoding="utf-8")
        self.assertIn("sync_agent_assets.py", sh_text)
        self.assertIn('"$@"', sh_text)
        self.assertNotIn("cp ", sh_text)
        self.assertIn("sync_agent_assets.py", ps1_text)
        self.assertIn("@Forwarded", ps1_text)
        self.assertNotIn("Copy-Item", ps1_text)


if __name__ == "__main__":
    unittest.main()
