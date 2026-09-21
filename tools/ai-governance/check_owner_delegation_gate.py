#!/usr/bin/env python3
"""Owner Direct Execution First / Delegation Necessity Gate (#2568).

This gate decides only whether an HR-01..HR-06 Owner may delegate a bounded
mechanical execution step to HR-DEV-01. It does not create a second queue,
state store, or Authority and it never authorizes product/architecture/quality
semantics to move to the Developer.
"""
from __future__ import annotations

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True

import argparse
import json
from dataclasses import dataclass, asdict
from typing import Sequence

OWNER_ROLES = frozenset({"HR-01", "HR-02", "HR-03", "HR-04", "HR-05", "HR-06"})
EXECUTOR_PROFILE = "HR-DEV-01"
WORK_NATURES = frozenset({"authority", "owner-executable", "local-execution"})
OWNER_CAPABILITIES = frozenset({"available", "unavailable"})

REASON_TO_CAPABILITY = {
    "LOCAL_CHECKOUT_REQUIRED": "local-checkout",
    "REPOSITORY_FILE_MUTATION_REQUIRES_LOCAL": "local-file-mutation",
    "LOCAL_BUILD_REQUIRED": "local-build",
    "LOCAL_TEST_ENV_REQUIRED": "local-test-env",
    "LOCAL_RUNTIME_REQUIRED": "local-runtime",
    "LOCAL_HARDWARE_REQUIRED": "local-hardware",
    "AUTHENTICATED_PROJECTV2_UNAVAILABLE_TO_OWNER": "authenticated-projectv2",
    "OWNER_TOOLING_CAPABILITY_GAP": "other-tooling",
}

ODG_OK = "ODG0"
ODG101 = "ODG101"  # invalid owner/executor identity
ODG102 = "ODG102"  # authority work may never be delegated
ODG103 = "ODG103"  # owner can execute directly
ODG104 = "ODG104"  # capability/reason mismatch or unsupported capability
ODG105 = "ODG105"  # evidence missing
ODG106 = "ODG106"  # invalid work/capability state


@dataclass(frozen=True)
class Decision:
    ok: bool
    code: str
    reason: str
    evidence: dict


def evaluate_delegation(*, authority_role: str, work_nature: str,
                        required_capability: str, owner_capability: str,
                        delegation_reason: str, executor_profile: str,
                        evidence: str) -> Decision:
    facts = {
        "authority_role": authority_role,
        "work_nature": work_nature,
        "required_capability": required_capability,
        "owner_capability": owner_capability,
        "delegation_reason": delegation_reason,
        "executor_profile": executor_profile,
        "evidence": evidence,
    }

    if authority_role not in OWNER_ROLES or executor_profile != EXECUTOR_PROFILE:
        return Decision(False, ODG101,
                        "delegation identity invalid: Owner must be HR-01..HR-06 and executor HR-DEV-01",
                        facts)
    if work_nature not in WORK_NATURES or owner_capability not in OWNER_CAPABILITIES:
        return Decision(False, ODG106, "invalid work_nature/owner_capability", facts)
    if work_nature == "authority":
        return Decision(False, ODG102,
                        "Authority/decision work cannot be delegated to Developer",
                        facts)
    if owner_capability == "available":
        return Decision(False, ODG103,
                        "Owner current capability is available; direct execution is mandatory",
                        facts)
    if not evidence.strip():
        return Decision(False, ODG105,
                        "delegation requires a concrete capability-gap evidence pointer",
                        facts)

    expected = REASON_TO_CAPABILITY.get(delegation_reason)
    if expected is None or expected != required_capability:
        return Decision(False, ODG104,
                        "delegation reason does not authorize the required capability",
                        facts)

    return Decision(True, ODG_OK,
                    "bounded mechanical delegation is necessary; Authority remains with Owner",
                    facts)


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--authority-role", required=True)
    parser.add_argument("--work-nature", required=True,
                        choices=sorted(WORK_NATURES))
    parser.add_argument("--required-capability", required=True,
                        choices=sorted(set(REASON_TO_CAPABILITY.values())))
    parser.add_argument("--owner-capability", required=True,
                        choices=sorted(OWNER_CAPABILITIES))
    parser.add_argument("--delegation-reason", required=True,
                        choices=sorted(REASON_TO_CAPABILITY))
    parser.add_argument("--executor-profile", default=EXECUTOR_PROFILE)
    parser.add_argument("--evidence", required=True)
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args(argv)

    decision = evaluate_delegation(
        authority_role=args.authority_role,
        work_nature=args.work_nature,
        required_capability=args.required_capability,
        owner_capability=args.owner_capability,
        delegation_reason=args.delegation_reason,
        executor_profile=args.executor_profile,
        evidence=args.evidence,
    )
    if args.json:
        print(json.dumps(asdict(decision), ensure_ascii=False, indent=2))
    else:
        verdict = "ALLOW" if decision.ok else "BLOCK"
        print(f"{verdict} [{decision.code}] {decision.reason}")
    return 0 if decision.ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
