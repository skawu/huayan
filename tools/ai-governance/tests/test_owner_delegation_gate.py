from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import check_owner_delegation_gate as MOD


def decide(**overrides):
    data = {
        "authority_role": "OWNER.ENGINEERING",
        "work_nature": "local-execution",
        "required_capability": "local-build",
        "owner_capability": "unavailable",
        "delegation_reason": "LOCAL_BUILD_REQUIRED",
        "executor_profile": "EXECUTOR.DEVELOPER",
        "evidence": "Issue #1 requires build.cmd in local Qt/C++ environment",
    }
    data.update(overrides)
    return MOD.evaluate_delegation(**data)


def test_local_build_gap_allows_bounded_delegation():
    d = decide()
    assert d.ok is True
    assert d.code == "ODG0"
    assert d.evidence["authority_role"] == "OWNER.ENGINEERING"
    assert d.evidence["executor_profile"] == "EXECUTOR.DEVELOPER"


def test_legacy_alias_input_is_immediately_normalized():
    d = decide(authority_role="HR-04", executor_profile="HR-DEV-01")
    assert d.ok is True
    assert d.evidence["authority_role_input"] == "HR-04"
    assert d.evidence["executor_profile_input"] == "HR-DEV-01"
    assert d.evidence["authority_role"] == "OWNER.ENGINEERING"
    assert d.evidence["executor_profile"] == "EXECUTOR.DEVELOPER"


def test_unknown_legacy_alias_fails_closed():
    d = decide(authority_role="HR-99")
    assert d.ok is False
    assert d.code == MOD.ODG101
    assert "unknown legacy role alias" in d.evidence["identity_error"]


def test_projectv2_tooling_gap_allows_mechanical_delegation():
    d = decide(
        work_nature="owner-executable",
        required_capability="authenticated-projectv2",
        delegation_reason="AUTHENTICATED_PROJECTV2_UNAVAILABLE_TO_OWNER",
        evidence="Owner connector lacks ProjectV2 mutation/readback; Issue #2557 receipt",
    )
    assert d.ok is True


def test_authority_work_never_delegates():
    d = decide(work_nature="authority")
    assert d.ok is False
    assert d.code == "ODG102"


def test_owner_capability_available_requires_direct_execution():
    d = decide(owner_capability="available")
    assert d.ok is False
    assert d.code == "ODG103"


def test_reason_capability_mismatch_fails_closed():
    d = decide(required_capability="local-runtime")
    assert d.ok is False
    assert d.code == "ODG104"


def test_missing_evidence_fails_closed():
    d = decide(evidence="   ")
    assert d.ok is False
    assert d.code == "ODG105"


def test_wrong_executor_family_fails_closed():
    d = decide(executor_profile="OWNER.ENGINEERING")
    assert d.ok is False
    assert d.code == "ODG101"


def test_invalid_owner_family_fails_closed():
    d = decide(authority_role="EXECUTOR.DEVELOPER")
    assert d.ok is False
    assert d.code == "ODG101"


def test_other_tooling_gap_requires_exact_reason_mapping():
    d = decide(
        work_nature="owner-executable",
        required_capability="other-tooling",
        delegation_reason="OWNER_TOOLING_CAPABILITY_GAP",
        evidence="Exact tool error: required mutation is unavailable in Owner runtime",
    )
    assert d.ok is True


def test_experience_owner_may_delegate_a_real_local_capability_gap() -> None:
    decision = MOD.evaluate_delegation(
        authority_role="OWNER.EXPERIENCE",
        work_nature="local-execution",
        required_capability="local-file-mutation",
        owner_capability="unavailable",
        delegation_reason="REPOSITORY_FILE_MUTATION_REQUIRES_LOCAL",
        executor_profile="EXECUTOR.DEVELOPER",
        evidence="#2945 bounded local mutation",
    )
    assert decision.ok is True
    assert decision.code == MOD.ODG_OK


def test_experience_owner_authority_work_can_never_be_delegated() -> None:
    decision = MOD.evaluate_delegation(
        authority_role="OWNER.EXPERIENCE",
        work_nature="authority",
        required_capability="local-file-mutation",
        owner_capability="unavailable",
        delegation_reason="REPOSITORY_FILE_MUTATION_REQUIRES_LOCAL",
        executor_profile="EXECUTOR.DEVELOPER",
        evidence="Experience Authority is not delegable",
    )
    assert decision.ok is False
    assert decision.code == MOD.ODG102


def test_experience_owner_available_capability_blocks_delegation() -> None:
    decision = MOD.evaluate_delegation(
        authority_role="OWNER.EXPERIENCE",
        work_nature="local-execution",
        required_capability="local-file-mutation",
        owner_capability="available",
        delegation_reason="REPOSITORY_FILE_MUTATION_REQUIRES_LOCAL",
        executor_profile="EXECUTOR.DEVELOPER",
        evidence="Owner can execute directly, so delegation is not allowed",
    )
    assert decision.ok is False
    assert decision.code == MOD.ODG103
