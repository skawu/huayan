from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import check_owner_delegation_gate as MOD


def decide(**overrides):
    data = {
        "authority_role": "HR-04",
        "work_nature": "local-execution",
        "required_capability": "local-build",
        "owner_capability": "unavailable",
        "delegation_reason": "LOCAL_BUILD_REQUIRED",
        "executor_profile": "HR-DEV-01",
        "evidence": "Issue #1 requires build.cmd in local Qt/C++ environment",
    }
    data.update(overrides)
    return MOD.evaluate_delegation(**data)


def test_local_build_gap_allows_bounded_delegation():
    d = decide()
    assert d.ok is True
    assert d.code == "ODG0"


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


def test_wrong_executor_fails_closed():
    d = decide(executor_profile="HR-01")
    assert d.ok is False
    assert d.code == "ODG101"


def test_invalid_owner_fails_closed():
    d = decide(authority_role="HR-DEV-01")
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


# --------------------------------------------------------------------------- #
# F28 (#2812) HR-06 machine role lock: HR-06 is an Owner like HR-01..HR-05 -
# it may delegate a bounded mechanical capability gap, and it may never delegate
# Authority work or bypass a capability it already has.
# --------------------------------------------------------------------------- #


def test_hr06_owner_may_delegate_a_real_local_capability_gap() -> None:
    decision = MOD.evaluate_delegation(
        authority_role="HR-06",
        work_nature="local-execution",
        required_capability="local-file-mutation",
        owner_capability="unavailable",
        delegation_reason="REPOSITORY_FILE_MUTATION_REQUIRES_LOCAL",
        executor_profile="HR-DEV-01",
        evidence="F28 #2812 HR-06 bounded local mutation",
    )
    assert decision.ok is True
    assert decision.code == MOD.ODG_OK


def test_hr06_authority_work_can_never_be_delegated() -> None:
    decision = MOD.evaluate_delegation(
        authority_role="HR-06",
        work_nature="authority",
        required_capability="local-file-mutation",
        owner_capability="unavailable",
        delegation_reason="REPOSITORY_FILE_MUTATION_REQUIRES_LOCAL",
        executor_profile="HR-DEV-01",
        evidence="HR-06 Authority is not delegable",
    )
    assert decision.ok is False
    assert decision.code == MOD.ODG102


def test_hr06_available_owner_capability_blocks_delegation() -> None:
    decision = MOD.evaluate_delegation(
        authority_role="HR-06",
        work_nature="local-execution",
        required_capability="local-file-mutation",
        owner_capability="available",
        delegation_reason="REPOSITORY_FILE_MUTATION_REQUIRES_LOCAL",
        executor_profile="HR-DEV-01",
        evidence="HR-06 can execute directly, so delegation is not allowed",
    )
    assert decision.ok is False
    assert decision.code == MOD.ODG103
