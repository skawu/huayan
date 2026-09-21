from __future__ import annotations

import inspect
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REPO_ROOT = ROOT.parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import check_owner_delegation_gate as odg  # noqa: E402


RULE = REPO_ROOT / ".agents" / "rules" / "owner-execution-delegation.md"
ROOT_CONTRACT = REPO_ROOT / "AGENTS.md"


def test_hr03_is_owner_role_independent_of_runtime_location() -> None:
    assert "HR-03" in odg.OWNER_ROLES
    decision = odg.evaluate_delegation(
        authority_role="HR-03",
        work_nature="authority",
        required_capability="local-checkout",
        owner_capability="unavailable",
        delegation_reason="LOCAL_CHECKOUT_REQUIRED",
        executor_profile="HR-DEV-01",
        evidence="role-neutrality regression",
    )
    assert decision.ok is False
    assert decision.code == odg.ODG102


def test_delegation_gate_authority_inputs_do_not_include_runtime_or_model() -> None:
    params = set(inspect.signature(odg.evaluate_delegation).parameters)
    assert params == {
        "authority_role",
        "work_nature",
        "required_capability",
        "owner_capability",
        "delegation_reason",
        "executor_profile",
        "evidence",
    }
    forbidden = {
        "runtime_location",
        "locality",
        "client",
        "provider",
        "model",
        "workspace",
    }
    assert params.isdisjoint(forbidden)


def test_local_capability_does_not_grant_developer_owner_authority() -> None:
    decision = odg.evaluate_delegation(
        authority_role="HR-04",
        work_nature="authority",
        required_capability="local-build",
        owner_capability="available",
        delegation_reason="LOCAL_BUILD_REQUIRED",
        executor_profile="HR-DEV-01",
        evidence="developer has local shell",
    )
    assert decision.ok is False
    assert decision.code == odg.ODG102


def test_active_rule_freezes_role_first_runtime_model_neutrality() -> None:
    text = RULE.read_text(encoding="utf-8")
    required = (
        "Role-first / runtime-model neutral",
        "Human role assignment -> ADS Role -> semantic Authority",
        "local/remote -> role",
        "client/provider/model -> role",
        "HR-03` 在本地运行时仍是项目交付负责人",
        "模型名称、厂商名称、客户端名称不得参与 Ready/Blocked",
        "Local Agent”只能表示执行位置/本地能力事实",
    )
    for phrase in required:
        assert phrase in text, phrase


def test_role_first_contract_lives_in_its_canonical_rule() -> None:
    """F28 (#2812) corrects the stale expectation: #2745 D81-c already sank the
    former ``AGENTS.md`` §2 role model into the delegation Rule, so the root
    contract stays a minimal pointer and the Rule is the canonical owner."""
    text = RULE.read_text(encoding="utf-8")
    required = (
        "## 2. 核心角色模型：Role-first Authority，运行载体中立",
        "### 2.0 Role 是唯一 Authority 身份；Local/Remote/Model 都不是角色",
        "Human role assignment -> ADS Role -> semantic Authority",
        "本地 HR-03 可以直接完成 WBS/DAG/依赖/优先级、Project 状态、Ready/调度/收口",
        "本地运行的 HR-01~HR-05 Owner 行使自身 Owner Authority **不需要 Developer execution packet**",
        "Local Execution Adapter 是 execution substrate guard，不是角色系统",
        "运行位置、宿主客户端、workspace、连接器/工具、供应商、Agent 产品名、模型名称只允许作为 capability/runtime/diagnostic metadata",
    )
    for phrase in required:
        assert phrase in text, phrase
    root = ROOT_CONTRACT.read_text(encoding="utf-8")
    assert "## 2. 核心角色模型" not in root
    assert ".agents/rules/owner-execution-delegation.md" in root


def test_root_contract_does_not_equate_local_with_developer_or_remote_with_owner() -> None:
    text = ROOT_CONTRACT.read_text(encoding="utf-8")
    forbidden = (
        "本地 Agent 只承担 Owner 无法直接完成的有界本地执行",
        "本地 Agent **不是**任务调度器、Owner、GitHub 生命周期管理器或自治项目经理",
        "Local Agent 是 Owner 的通用、可复用本地执行能力",
    )
    for phrase in forbidden:
        assert phrase not in text, phrase


def test_runtime_location_or_model_is_not_a_delegation_reason() -> None:
    reasons = set(odg.REASON_TO_CAPABILITY)
    forbidden_fragments = ("REMOTE", "MODEL", "PROVIDER", "CLIENT", "CODEBUDDY", "CHATGPT")
    assert not any(
        fragment in reason
        for reason in reasons
        for fragment in forbidden_fragments
    )


def test_hr06_authority_is_independent_of_runtime_client_and_model() -> None:
    """F28 (#2812): HR-06 is a machine role, not a location/client/model fact."""
    assert "HR-06" in odg.OWNER_ROLES
    params = set(inspect.signature(odg.evaluate_delegation).parameters)
    for forbidden in ("runtime_location", "locality", "client", "provider",
                      "model", "workspace"):
        assert forbidden not in params
    decision = odg.evaluate_delegation(
        authority_role="HR-06",
        work_nature="authority",
        required_capability="local-build",
        owner_capability="available",
        delegation_reason="LOCAL_BUILD_REQUIRED",
        executor_profile="HR-DEV-01",
        evidence="HR-06 runtime/model neutrality regression",
    )
    assert decision.ok is False
    assert decision.code == odg.ODG102
    executable = odg.evaluate_delegation(
        authority_role="HR-06",
        work_nature="local-execution",
        required_capability="local-file-mutation",
        owner_capability="unavailable",
        delegation_reason="REPOSITORY_FILE_MUTATION_REQUIRES_LOCAL",
        executor_profile="HR-DEV-01",
        evidence="HR-06 bounded local mutation regardless of runtime",
    )
    assert executable.ok is True
    assert executable.code == odg.ODG_OK
