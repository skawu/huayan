# Huayan AI Review Checklist

Use this checklist when reviewing AI-generated Issues, Pull Requests, documentation, design specifications or acceptance comments.

## 1. Basic traceability

- [ ] Is the work linked to a GitHub Issue, PR or explicit owner instruction?
- [ ] Is the scope clear?
- [ ] Are the deliverables stored in GitHub rather than only in chat?
- [ ] Are assumptions and risks disclosed?

## 2. Context compliance

- [ ] Did the AI read the required `context_refs`?
- [ ] Did the AI check `PROJECT_CONTEXT.md`?
- [ ] Did the AI check `AI_WORKFLOW.md`?
- [ ] Did the AI check `DECISION_LOG.md` before changing direction or architecture?
- [ ] Did the output avoid contradicting accepted decisions?

## 3. Scope control

- [ ] Does the work stay within the Issue scope?
- [ ] Is unrelated refactoring avoided?
- [ ] Are product, design and development tasks separated where appropriate?
- [ ] Is the result small enough to review?

## 4. Product review

- [ ] Is the target user or scenario clear?
- [ ] Is the problem being solved clear?
- [ ] Is non-scope clearly stated?
- [ ] Does the output help planning, development or acceptance?

## 5. UI/UX review

- [ ] Does the output reflect modern industrial HMI/SCADA product quality?
- [ ] Are states covered: empty, normal, error/validation where relevant?
- [ ] Are interaction flows clear?
- [ ] Is there developer handoff value?
- [ ] Is it more than a text-heavy concept document?

## 6. Engineering review

- [ ] Is the change minimal and focused?
- [ ] Are changed files explained?
- [ ] Is validation evidence included?
- [ ] Are Runtime/Designer startup and QML resource impacts considered where relevant?
- [ ] Are build/install/package impacts considered where relevant?

## 7. Acceptance conclusion

Choose one:

- [ ] Accepted
- [ ] Accepted with follow-up task
- [ ] Needs rework
- [ ] Rejected
- [ ] Blocked

## 8. Required review comment format

```markdown
## Review Result

Status: Accepted / Accepted with follow-up / Needs rework / Rejected / Blocked

### Evidence reviewed
- ...

### Pass points
- ...

### Issues found
- ...

### Required next action
- ...
```
