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
import check_text_encoding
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

## 依赖
- none

## 停止条件
- scope drift

- Classification: atomic-task
- Claimability: claimable
- Route ID: review.pr
- Validation profile: review
- Owner Gate: not-required
- Next action: claim
- Max Rounds: 3
- Definition of Done: 验收标准逐项满足，确定性验证通过
"""

VALID_PR = """Closes #1

## 范围
One scope.

## 不做范围
None.

## 变更文件
- a

## Validation Profile
- Profile: review
- Source: .agents/registry.json

## 验证证据
- Profile: review
- Base / Head: a / b
- Result: PASS
- Classification: n/a
- Evidence / Limitation: test

## Owner Gate
- status: not-required

## 风险与限制
- none
"""

VALID_TEMPLATE = """Closes #N

## 范围
<!-- scope -->

## 不做范围
<!-- non-scope -->

## 变更文件
- path

## Validation Profile
- Profile: <validation-profile>
- Source: .agents/registry.json

## 验证证据
| Profile | Base / Head | Result | Classification | Evidence / Limitation |
|---|---|---|---|---|
| <validation-profile> | <base> / <head> | PASS / FAIL / NOT-RUN / BLOCKED | n/a | <reason> |

## Owner Gate
- not-required

## 风险与限制
- <risk>
"""


def valid_registry() -> dict:
    return {
        "schema_version": 4,
        "name": "test",
        "authority": {
            "root_contract": "AGENTS.md",
            "human_index": ".agents/README.md",
            "task_source": "GitHub Issue / Pull Request",
            "product_entry": "docs/README.md",
            "machine_facts": ["src/"],
        },
        "status_values": [
            "active", "restricted", "manual-only", "redirected", "retired", "needs-review"
        ],
        "phase_enum": ["intake", "plan", "implement", "validate", "review", "deliver", "complete"],
        "instruction_scopes": [],
        "rules": [
            {
                "id": "git-review",
                "path": ".agents/rules/git-review.md",
                "status": "active",
                "owner": "owner",
                "risk": "high",
                "conflicts_with": [],
            },
            {
                "id": "security",
                "path": ".agents/rules/security.md",
                "status": "active",
                "owner": "owner",
                "risk": "critical",
                "conflicts_with": [],
            },
        ],
        "cross_cutting_rules": [{"id": "security", "applies_when": "all tasks"}],
        "skills": [
            {
                "id": "atomic-task-gate",
                "path": ".agents/skills/atomic-task-gate/SKILL.md",
                "status": "active",
                "category": "core",
                "risk": "high",
                "owner_gate": False,
            },
            {
                "id": "code-review",
                "path": ".agents/skills/code-review/SKILL.md",
                "status": "active",
                "category": "core",
                "risk": "high",
                "owner_gate": False,
            },
            {
                "id": "legacy",
                "path": ".agents/skills/legacy/SKILL.md",
                "status": "redirected",
                "category": "compatibility",
                "risk": "low",
                "owner_gate": False,
                "replaced_by": "code-review",
            },
        ],
        "memory_layers": [
            {
                "id": "shared-memory",
                "path": ".agents/memory/README.md",
                "status": "active",
                "canonical": False,
                "authoritative_over": ["private"],
                "subordinate_to": ["AGENTS.md"],
            }
        ],
        "validation_profiles": [
            {"id": "review", "canonical_source": "PR", "required_checks": ["review"]}
        ],
        "task_routes": [
            {
                "id": "review.pr",
                "rules": ["git-review"],
                "skills": ["code-review"],
                "phase_skills": {
                    "intake": [],
                    "plan": [],
                    "implement": [],
                    "validate": [],
                    "review": ["code-review"],
                    "deliver": [],
                    "complete": [],
                },
                "semantic_sources": ["Issue"],
                "machine_sources": ["diff"],
                "validation_profile": "review",
                "stop_conditions": ["missing diff"],
            }
        ],
        "adapters": [
            {
                "id": "adapter-manifest",
                "path": ".agents/adapters/manifest.json",
                "status": "active",
                "canonical": False,
                "required": True,
            }
        ],
        "external_assets": [
            {
                "id": "external-snapshot",
                "path": ".agents/external/external.md",
                "status": "manual-only",
                "canonical": False,
            }
        ],
        "governance_policies": {
            "required_routes": ["review.pr"],
            "writable_routes": [],
            "writable_route_required_skills": [
                "atomic-task-gate", "branch-lifecycle", "validation", "git-commit", "pr"
            ],
            "implementation_routes": [],
            "implementation_required_skills": ["coding"],
            "exact_route_skills": {"review.pr": ["code-review"]},
            "required_route_skills": {},
            "deprecated_references": [
                {
                    "id": "old-root",
                    "pattern": "docs/05-ai-project-os",
                    "allowed_paths": [".github/documentation-restructuring/**"],
                },
                {
                    "id": "legacy-skill",
                    "pattern": "legacy",
                    "allowed_paths": [".agents/skills/legacy/SKILL.md"],
                },
            ],
            "memory": {"max_summary_lines": 150},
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

    def write_bytes(self, path: str, value: bytes) -> None:
        target = self.root / path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(value)

    def save_registry(self) -> None:
        self.write(
            ".agents/registry.json",
            json.dumps(self.registry, ensure_ascii=False, indent=2) + "\n",
        )

    def _populate(self) -> None:
        self.write("AGENTS.md", "# Contract\n")
        self.write(".agents/README.md", "# Agents\n\n- `review.pr`\n")
        self.write(".agents/memory/README.md", "# Memory\n")
        self.write(".agents/templates/PR_TEMPLATE.md", VALID_TEMPLATE)
        self.write(".agents/templates/issue-intake.md", "# Intake\n")
        self.write(".agents/templates/atomic-task-plan.md", "# Plan\n")
        self.write(".agents/templates/review-evidence.md", "# Evidence\n")
        self.write(".agents/rules/git-review.md", "# Rule\n")
        self.write(".agents/rules/security.md", "# Security\n")
        self.write(
            ".agents/skills/atomic-task-gate/SKILL.md",
            FULL_SKILL.format(name="atomic-task-gate"),
        )
        self.write(
            ".agents/skills/code-review/SKILL.md",
            FULL_SKILL.format(name="code-review"),
        )
        self.write(".agents/skills/legacy/SKILL.md", REDIRECT_SKILL)
        self.write(
            ".agents/adapters/manifest.json",
            json.dumps({"schema_version": 1, "canonical": False, "adapters": []}) + "\n",
        )
        self.write(".agents/external/external.md", "snapshot\n")
        self.write(".agents/memory/MEMORY.md", "# Memory\n")
        self.write(".agents/memory/index.md", "# Index\n")
        self.write(
            ".agents/memory/topics/topic.md",
            "# Topic\n\n> lifecycle: active-derived\n> source_type: test\n"
            "> source_ref: #1\n> reviewed_on: 2026-08-04\n\nText.\n",
        )
        self.save_registry()


class GovernanceTests(unittest.TestCase):
    def setUp(self) -> None:
        self.fx = Fixture()

    def tearDown(self) -> None:
        self.fx.close()

    @staticmethod
    def codes(reporter) -> set[str]:
        return {item.code for item in reporter.items}

    def test_positive_registry_format_routes_memory_and_template(self) -> None:
        self.assertEqual(len(validate_registry(Registry.load(self.fx.root))), 0)
        self.assertEqual(check_agent_assets.check(self.fx.root).error_count, 0)
        self.assertEqual(check_agent_skill_format.check(self.fx.root).error_count, 0)
        self.assertEqual(check_agent_routes.check(self.fx.root).error_count, 0)
        self.assertEqual(check_agent_memory.check(self.fx.root).error_count, 0)
        self.assertEqual(check_agent_tool_neutrality.check(self.fx.root).error_count, 0)
        self.assertEqual(
            check_pr_text(
                VALID_TEMPLATE,
                registry=None,
                profile_id=None,
                template_mode=True,
                source="template.md",
            ).error_count,
            0,
        )

    def test_duplicate_skill_id_fails(self) -> None:
        self.fx.registry["skills"].append(copy.deepcopy(self.fx.registry["skills"][0]))
        self.fx.save_registry()
        self.assertIn("R006", self.codes(check_agent_assets.check(self.fx.root)))

    def test_redirect_cycle_fails(self) -> None:
        self.fx.registry["skills"][2]["replaced_by"] = "legacy"
        self.fx.save_registry()
        self.assertIn("R022", self.codes(check_agent_assets.check(self.fx.root)))

    def test_bad_redirect_fails(self) -> None:
        self.fx.registry["skills"][2]["replaced_by"] = "missing"
        self.fx.save_registry()
        self.assertIn("R019", self.codes(check_agent_assets.check(self.fx.root)))

    def test_missing_registered_asset_fails(self) -> None:
        (self.fx.root / ".agents/skills/code-review/SKILL.md").unlink()
        self.assertTrue({"R015", "A002"} & self.codes(check_agent_assets.check(self.fx.root)))

    def test_unregistered_actual_asset_fails(self) -> None:
        self.fx.write(".agents/skills/rogue/SKILL.md", FULL_SKILL.format(name="rogue"))
        self.assertIn("A001", self.codes(check_agent_assets.check(self.fx.root)))

    def test_route_profile_exact_skill_and_readme_fail(self) -> None:
        route = self.fx.registry["task_routes"][0]
        route["validation_profile"] = "missing"
        route["skills"] = ["atomic-task-gate"]
        self.fx.write(".agents/README.md", "# no route\n")
        self.fx.save_registry()
        codes = self.codes(check_agent_routes.check(self.fx.root)) | self.codes(
            check_agent_assets.check(self.fx.root)
        )
        self.assertIn("R037", codes)
        self.assertIn("T004", codes)
        self.assertIn("T009", codes)

    def test_deprecated_and_broken_reference_fail(self) -> None:
        self.fx.write(
            ".agents/commands/old.md",
            "Use docs/05-ai-project-os now.\n[missing](missing.md)\n",
        )
        codes = self.codes(check_agent_references.check(self.fx.root))
        self.assertIn("F001", codes)
        self.assertIn("F003", codes)

    def test_redirect_reference_in_command_fails(self) -> None:
        self.fx.write(".agents/commands/review.md", "Call legacy.\n")
        self.assertIn("C001", self.codes(check_agent_command_freshness.check(self.fx.root)))

    def test_skill_missing_section_fails(self) -> None:
        path = self.fx.root / ".agents/skills/code-review/SKILL.md"
        path.write_text(
            FULL_SKILL.format(name="code-review").replace(
                "## Stop conditions\nStop.\n", ""
            ),
            encoding="utf-8",
        )
        self.assertIn("S004", self.codes(check_agent_skill_format.check(self.fx.root)))

    def test_tool_front_matter_and_bad_adapter_target_fail(self) -> None:
        path = self.fx.root / ".agents/skills/code-review/SKILL.md"
        path.write_text(
            FULL_SKILL.format(name="code-review").replace(
                "description: Test Skill.", "description: Test Skill.\nmode: subagent"
            ),
            encoding="utf-8",
        )
        manifest = {
            "schema_version": 1,
            "canonical": False,
            "adapters": [
                {
                    "id": "bad",
                    "source": ".agents/adapters/manifest.json",
                    "target": ".vscode/agent.md",
                }
            ],
        }
        self.fx.write(".agents/adapters/manifest.json", json.dumps(manifest) + "\n")
        codes = self.codes(check_agent_tool_neutrality.check(self.fx.root))
        self.assertIn("N001", codes)
        self.assertIn("N009", codes)

    def test_memory_metadata_sensitive_dynamic_and_stale_fail(self) -> None:
        self.fx.write(
            ".agents/memory/topics/bad.md",
            "# Bad\n\n> lifecycle: active-derived\n> source_type: test\n"
            "> source_ref: #9\n> reviewed_on: 2026-01-01\n> review_due: 2000-01-01\n\n"
            "Current PR #9 is open.\nC:\\Users\\alice\\token.txt\n",
        )
        codes = self.codes(check_agent_memory.check(self.fx.root))
        self.assertIn("M004", codes)
        self.assertIn("M015", codes)
        self.assertIn("M016", codes)

    def test_issue_positive_non_atomic_and_missing_sections(self) -> None:
        self.assertEqual(check_issue_text(VALID_ISSUE).error_count, 0)
        bad = VALID_ISSUE.replace("Classification: atomic-task", "Classification: parent")
        self.assertIn("G012", self.codes(check_issue_text(bad)))
        missing = VALID_ISSUE.replace("## 依赖\n- none\n\n", "").replace(
            "## 停止条件\n- scope drift\n\n", ""
        )
        self.assertIn("G002", self.codes(check_issue_text(missing)))

    def test_issue_work_closure_max_rounds_fail_closed(self) -> None:
        # G030: missing, 0, >5 and non-integer all fail closed (Issue #2212).
        self.assertNotIn("G030", self.codes(check_issue_text(VALID_ISSUE)))
        missing = VALID_ISSUE.replace("- Max Rounds: 3\n", "")
        self.assertIn("G030", self.codes(check_issue_text(missing)))
        too_high = VALID_ISSUE.replace("- Max Rounds: 3", "- Max Rounds: 6")
        self.assertIn("G030", self.codes(check_issue_text(too_high)))
        zero = VALID_ISSUE.replace("- Max Rounds: 3", "- Max Rounds: 0")
        self.assertIn("G030", self.codes(check_issue_text(zero)))
        non_integer = VALID_ISSUE.replace("- Max Rounds: 3", "- Max Rounds: abc")
        self.assertIn("G030", self.codes(check_issue_text(non_integer)))

    def test_issue_work_closure_dod_fail_closed(self) -> None:
        # G031: Definition of Done / DoD must be present and non-empty (Issue #2212).
        self.assertNotIn("G031", self.codes(check_issue_text(VALID_ISSUE)))
        missing = VALID_ISSUE.replace("- Definition of Done: 验收标准逐项满足，确定性验证通过\n", "")
        self.assertIn("G031", self.codes(check_issue_text(missing)))
        empty = VALID_ISSUE.replace(
            "- Definition of Done: 验收标准逐项满足，确定性验证通过",
            "- Definition of Done:",
        )
        self.assertIn("G031", self.codes(check_issue_text(empty)))

    def test_pr_positive_placeholder_missing_risk_and_not_run_reason(self) -> None:
        registry = Registry.load(self.fx.root)
        self.assertEqual(
            check_pr_text(
                VALID_PR,
                registry=registry,
                profile_id="review",
                template_mode=False,
                source="pr.md",
            ).error_count,
            0,
        )
        placeholder = VALID_PR.replace(
            "Evidence / Limitation: test", "Evidence / Limitation: <TBD>"
        )
        self.assertIn(
            "P008",
            self.codes(
                check_pr_text(
                    placeholder,
                    registry=registry,
                    profile_id="review",
                    template_mode=False,
                    source="pr.md",
                )
            ),
        )
        missing_risk = VALID_PR.split("## 风险与限制", 1)[0]
        self.assertIn(
            "P001",
            self.codes(
                check_pr_text(
                    missing_risk,
                    registry=registry,
                    profile_id="review",
                    template_mode=False,
                    source="pr.md",
                )
            ),
        )
        no_reason = VALID_PR.replace("Result: PASS", "Result: NOT-RUN").replace(
            "Evidence / Limitation: test", "Evidence / Limitation: none"
        )
        self.assertIn(
            "P015",
            self.codes(
                check_pr_text(
                    no_reason,
                    registry=registry,
                    profile_id="review",
                    template_mode=False,
                    source="pr.md",
                )
            ),
        )

    def test_adapter_must_be_noncanonical(self) -> None:
        self.fx.registry["adapters"][0]["canonical"] = True
        self.fx.save_registry()
        self.assertIn("R041", self.codes(check_agent_assets.check(self.fx.root)))

    def test_invalid_registry_types_fail_without_crash(self) -> None:
        self.fx.registry["status_values"] = [{"bad": True}]
        self.fx.registry["rules"][0]["path"] = None
        self.fx.save_registry()
        self.assertGreater(check_agent_assets.check(self.fx.root).error_count, 0)

    def test_encoding_invalid_utf8_mojibake_and_missing_target_fail(self) -> None:
        self.fx.write_bytes("bad.md", b"\xff\xfe")
        self.fx.write("mojibake.md", "Ã broken\n")
        reporter = check_text_encoding.check(
            self.fx.root,
            ["bad.md", "mojibake.md", "missing.md"],
            strict=True,
        )
        codes = self.codes(reporter)
        self.assertIn("E001", codes)
        self.assertIn("E005", codes)
        self.assertIn("E008", codes)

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


def _code_review_skill_text(repo_root: Path) -> str:
    return (repo_root / ".agents" / "skills" / "code-review" / "SKILL.md").read_text(
        encoding="utf-8"
    )


def _first_answer_envelope_required_markers() -> list[str]:
    """首答 Gate envelope 10 项对应的核心判定标记（见 code-review SKILL.md）。"""
    return [
        "首答 Gate envelope",          # 章节标题
        "Registry source",            # 1
        "Route ID",                   # 2
        "review.pr",                  # 2 值
        "Validation profile",         # 3
        "review",                     # 3 值
        "canonical task classification",  # 4
        "Atomic Task Gate",           # 5
        "Owner Gate",                 # 6
        "不创建 / 不切换实现分支",       # 7
        "Machine precheck",           # 8
        "active Skill",               # 9
        "code-review",                # 9 值
        "CI status not inspected by private-repository policy",  # 10
    ]


class CodeReviewFirstAnswerGateEnvelopeTests(unittest.TestCase):
    """Issue #2158 targeted：code-review 首答 Gate envelope 正/负例。"""

    def test_real_code_review_skill_has_full_envelope(self) -> None:
        text = _code_review_skill_text(ROOT.parents[1])
        missing = [m for m in _first_answer_envelope_required_markers() if m not in text]
        self.assertEqual(
            missing,
            [],
            f"code-review SKILL.md 缺失首答 Gate envelope 核心项: {missing}",
        )
        # 10 项标题顺序存在且 envelope 不改变 Review 只读边界
        self.assertIn("首答 Gate envelope（冻结）", text)
        self.assertIn("首答 Gate envelope **不改变 Review Owner 边界**", text)

    def test_missing_envelope_in_synthetic_skill_fails(self) -> None:
        fx = Fixture()
        try:
            # 用不含首答 envelope 的精简 SKILL 替换 code-review
            fx.write(
                ".agents/skills/code-review/SKILL.md",
                FULL_SKILL.format(name="code-review"),
            )
            text = fx.root.joinpath(
                ".agents/skills/code-review/SKILL.md"
            ).read_text(encoding="utf-8")
            missing = [
                m for m in _first_answer_envelope_required_markers() if m not in text
            ]
            self.assertGreater(
                len(missing),
                0,
                "负例用例失效：精简 SKILL 不应满足首答 envelope",
            )
        finally:
            fx.close()


if __name__ == "__main__":
    unittest.main()
