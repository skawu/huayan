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
        "Local Agent\u201d只能表示执行位置/本地能力事实",
    )
    for phrase in required:
        assert phrase in text, phrase


def test_runtime_location_or_model_is_not_a_delegation_reason() -> None:
    reasons = set(odg.REASON_TO_CAPABILITY)
    forbidden_fragments = ("REMOTE", "MODEL", "PROVIDER", "CLIENT", "CODEBUDDY", "CHATGPT")
    assert not any(
        fragment in reason
        for reason in reasons
        for fragment in forbidden_fragments
    )
