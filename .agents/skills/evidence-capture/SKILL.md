---
name: evidence-capture
description: Capture Huayan screenshots, recordings, UI proof, and demonstration evidence with sanitization and traceability while not replacing validation or committing sensitive information.
---

# evidence-capture

## Purpose

Use this Skill to collect visual or demonstration evidence for Huayan UI, release, review, or acceptance work.

This Skill captures evidence. It does not replace build/test validation, approve behavior, or permit sensitive information to be committed.

## When to use

- When a PR, Issue, release, or review asks for screenshots, recordings, or UI proof.
- When verifying Designer / Runtime visual behavior.
- When documenting a demo or acceptance path.
- When evidence is needed for reviewer or Owner Gate decision-making.

## Inputs

- GitHub Issue / PR evidence request.
- Target app, screen, flow, viewport, and scenario.
- Build/run command or already-running app URL/window.
- Required privacy, masking, and storage instructions.

## Outputs

- Screenshot, recording, or short demo evidence.
- Command/run context used to capture the evidence.
- Sanitization statement.
- GitHub Issue / PR comment linking or describing the evidence.

## Steps

1. Confirm the evidence request and target scenario.
2. Confirm no secrets, tokens, customer data, private URLs, production configs, or personal data are visible.
3. Run the minimum required app or target flow.
4. Capture screenshots or recordings using the appropriate local tool.
5. Inspect the artifact before sharing.
6. Redact or discard any artifact containing sensitive information.
7. Write back the evidence summary, capture context, and sanitization statement.
8. Keep evidence out of commits unless the Issue explicitly asks for committed documentation assets and they are safe.

## Validation

- Artifact matches the requested screen, flow, or scenario.
- Artifact is inspected for sensitive information.
- Evidence is linked to the exact Issue / PR and capture context.
- Build/test validation remains separate and is not replaced by visual proof.

## GitHub write-back

Write back:

- What was captured.
- Date/time and app/build context.
- Sanitization result.
- Known limitations, such as partial flow, failed launch, or missing environment.
- Link or attachment reference when available.

## Forbidden

- Do not commit secrets, credentials, tokens, customer data, private URLs, production config, or personal data.
- Do not treat screenshots or recordings as a substitute for required validation.
- Do not capture unrelated private desktop content.
- Do not publish unreviewed evidence artifacts.
- Do not fabricate UI proof.

## Stop conditions

Stop and write back when:

- Sensitive data is visible and cannot be redacted safely.
- The app cannot be launched or the target flow cannot be reached.
- The evidence request is unclear or conflicts with privacy rules.
- The capture would require unapproved production access or external credentials.

## 3O alignment

- OpenSpec defines what evidence is required for acceptance.
- OpenCode may produce runnable changes that evidence capture demonstrates.
- OMO may coordinate evidence review, but evidence does not override validation or Owner Gate.

## Examples / QA scenarios

- Correct: Capture a Runtime screen after local launch, inspect it, and write a sanitized evidence note to the PR.
- Correct: Stop when a screenshot includes a token or customer name and request a safe capture target.
- Incorrect: Claim tests passed because a screenshot looks correct.
- Incorrect: Commit a raw recording containing private desktop notifications.
