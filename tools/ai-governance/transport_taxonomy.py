#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""S2-B7 failure-taxonomy boundary (issue #2552, addendum `5476830351`).

A transport / encoding / subprocess decode / tooling failure while reading or
executing ``gh`` / ``git`` / Python adapters must fail closed as a TECHNICAL
classification -- it must never be classified or persisted as an Owner Gate
BLOCK, and must never synthesize an Owner decision.  Only a live canonical
Owner Gate fact (readable static contract + readable live admission facts that
prove a non-executable Owner Gate) may produce the canonical Owner Gate BLOCK.
"""
from __future__ import annotations

import json
import subprocess
from typing import Any

#: Dedicated fail-closed code for technical/transport/tooling unreadability.
#: It is intentionally distinct from every canonical Owner Gate verdict code
#: (``GATE-ST-207``) and from the generic admission failure, so a transport
#: outage can never be misread as an Owner decision.
TRANSPORT_BLOCK_CODE = "TRANSPORT-TOOLING-UNREADABLE"

#: Exception classes that identify a technical/transport/tooling failure.
TRANSPORT_EXCEPTIONS: tuple[type[BaseException], ...] = (
    UnicodeDecodeError,
    UnicodeError,
    json.JSONDecodeError,
    OSError,
    subprocess.SubprocessError,
    TypeError,
    ValueError,
)

#: Classification classes.
CLASS_TRANSPORT = "transport"
CLASS_DECODE = "decode"
CLASS_TOOLING = "tooling"
CLASS_CANONICAL = "canonical"

#: Owner Gate fact states that the taxonomy may ever report.
OWNER_GATE_UNKNOWN = "unknown"
OWNER_GATE_BLOCKED = "blocked"
OWNER_GATE_EXECUTABLE = "executable"

#: Codes that are canonical Owner Gate verdicts (produced ONLY from readable
#: live/static Owner Gate facts).
CANONICAL_OWNER_GATE_CODES = frozenset({"GATE-ST-207"})

_CLASS_BY_EXCEPTION: list[tuple[type[BaseException], str]] = [
    (UnicodeDecodeError, CLASS_DECODE),
    (UnicodeError, CLASS_DECODE),
    (json.JSONDecodeError, CLASS_DECODE),
    (subprocess.SubprocessError, CLASS_TRANSPORT),
    (OSError, CLASS_TRANSPORT),
]


def classify(exc: BaseException | None) -> dict[str, Any]:
    """Classify a technical failure from its actual cause.

    The returned report always carries ``synthetic_owner_gate=False`` and
    ``owner_gate_fact_state="unknown"``: a transport/tooling failure proves
    nothing about the Owner Gate, so no Owner decision may be synthesized.
    """
    if exc is None:
        cause = CLASS_TOOLING
    else:
        cause = CLASS_TOOLING
        for exc_type, name in _CLASS_BY_EXCEPTION:
            if isinstance(exc, exc_type):
                cause = name
                break
    return {
        "class": cause,
        "code": TRANSPORT_BLOCK_CODE,
        "blocked": True,
        "synthetic_owner_gate": False,
        "owner_gate_fact_state": OWNER_GATE_UNKNOWN,
        "reason": f"{cause}: {exc}",
    }


def is_canonical_owner_gate_code(code: str | None) -> bool:
    """True only for codes that are canonical Owner Gate verdicts."""
    return str(code or "") in CANONICAL_OWNER_GATE_CODES


def canonical_owner_gate_block(reason: str) -> dict[str, Any]:
    """Canonical Owner Gate BLOCK -- only callable with readable live facts."""
    return {
        "class": CLASS_CANONICAL,
        "code": "GATE-ST-207",
        "blocked": True,
        "synthetic_owner_gate": False,
        "owner_gate_fact_state": OWNER_GATE_BLOCKED,
        "reason": reason,
    }
