#!/usr/bin/env python3
"""Owner Direct Execution First / Delegation Necessity Gate (#2568 / #2945).

Role semantics come only from the canonical Role Catalog + Huayan Project Role
Manifest.  Legacy role aliases are accepted as input during migration, then
immediately normalized; they are never emitted as new semantic Authority.

This gate decides only whether an accountable Owner may delegate a bounded
mechanical execution step to an enabled Executor Profile.  It creates no queue,
state store, or semantic Authority and never transfers Owner Authority.
"""
from __future__ import annotations

import sys as _sys

_sys.dont_write_bytecode = True

import argparse
import json
from dataclasses import dataclass, asdict
from typing import Sequence

from agent_governance import roles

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
ODG101 = "ODG101"  # invalid/disabled Owner or Executor profile
ODG102 = "ODG102"  # authority work may never be delegated
ODG103 = "ODG103"  # Owner can execute directly
ODG104 = "ODG104"  # capability/reason mismatch or unsupported capability
ODG105 = "ODG105"  # evidence missing
ODG106 = "ODG106"  # invalid work/capability state


@dataclass(frozen=True)
class Decision:
    ok: bool
    code: str
    reason: str
    evidence: dict


def _identity_facts(authority_role: str, executor_profile: str) -> tuple[dict, str | None, str | None]:
    facts = {
        "authority_role_input": authority_role,
        "executor_profile_input": executor_profile,
    }
    try:
        model = roles.load_role_model()
        owner = roles.normalize_role_id(authority_role, model=model)
        executor = roles.normalize_role_id(executor_profile, model=model)
        if roles.role_family(owner, model=model) != "owner":
            raise roles.RoleModelError(f"authority profile is not an Owner: {owner}")
        if roles.role_family(executor, model=model) != "executor":
            raise roles.RoleModelError(f"execution profile is not an Executor: {executor}")
        if not roles.is_enabled_profile(owner, model=model):
            raise roles.RoleModelError(f"Owner profile is disabled by Project Role Manifest: {owner}")
        if not roles.is_enabled_profile(executor, model=model):
            raise roles.RoleModelError(f"Executor profile is disabled by Project Role Manifest: {executor}")
    except roles.RoleModelError as exc:
        facts["identity_error"] = str(exc)
        return facts, None, None
    facts["authority_role"] = owner
    facts["executor_profile"] = executor
    return facts, owner, executor


def evaluate_delegation(*, authority_role: str, work_nature: str,
                        required_capability: str, owner_capability: str,
                        delegation_reason: str, executor_profile: str,
                        evidence: str) -> Decision:
    identity, owner, executor = _identity_facts(authority_role, executor_profile)
    facts = {
        **identity,
        "work_nature": work_nature,
        "required_capability": required_capability,
        "owner_capability": owner_capability,
        "delegation_reason": delegation_reason,
        "evidence": evidence,
    }

    if owner is None or executor is None:
        return Decision(False, ODG101,
                        "delegation identity invalid or disabled by the canonical Role Model",
                        facts)
    if work_nature not in WORK_NATURES or owner_capability not in OWNER_CAPABILITIES:
        return Decision(False, ODG106, "invalid work_nature/owner_capability", facts)
    if work_nature == "authority":
        return Decision(False, ODG102,
                        "Authority/decision work cannot be delegated to an Executor",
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


def _default_executor_profile() -> str:
    model = roles.load_role_model()
    enabled = roles.enabled_executor_profiles(model=model)
    if len(enabled) != 1:
        raise roles.RoleModelError(
            "--executor-profile is required when Project Role Manifest enables != 1 Executor Profile"
        )
    return enabled[0]


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--authority-role", required=True,
                        help="canonical Owner Profile; legacy alias accepted only as compatibility input")
    parser.add_argument("--work-nature", required=True,
                        choices=sorted(WORK_NATURES))
    parser.add_argument("--required-capability", required=True,
                        choices=sorted(set(REASON_TO_CAPABILITY.values())))
    parser.add_argument("--owner-capability", required=True,
                        choices=sorted(OWNER_CAPABILITIES))
    parser.add_argument("--delegation-reason", required=True,
                        choices=sorted(REASON_TO_CAPABILITY))
    parser.add_argument("--executor-profile",
                        help="canonical Executor Profile; omitted only when the manifest enables exactly one")
    parser.add_argument("--evidence", required=True)
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args(argv)

    try:
        executor_profile = args.executor_profile or _default_executor_profile()
    except roles.RoleModelError as exc:
        if args.json:
            print(json.dumps({"ok": False, "code": ODG101, "reason": str(exc)},
                             ensure_ascii=False, indent=2))
        else:
            print(f"BLOCK [{ODG101}] {exc}")
        return 1

    decision = evaluate_delegation(
        authority_role=args.authority_role,
        work_nature=args.work_nature,
        required_capability=args.required_capability,
        owner_capability=args.owner_capability,
        delegation_reason=args.delegation_reason,
        executor_profile=executor_profile,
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
