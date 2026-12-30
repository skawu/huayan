"""Read-only/synthetic and real temporary Git tests for the narrow scope gate."""
from __future__ import annotations

import json
import os
from pathlib import Path
import re
import subprocess
import tempfile
import textwrap
import unittest
from unittest.mock import patch

from designer_scope_gate import (
    DESIGNER_QT, FULL_QT, PILOT_PATHS, eligible_raw, eligible_revision,
    verify_scope_results,
)


def record(path: bytes, *, status: bytes = b"M", old_mode: bytes = b"100644",
           new_mode: bytes = b"100644", old_blob: bytes = b"1" * 40,
           new_blob: bytes = b"2" * 40) -> bytes:
    return b":" + b" ".join((old_mode, new_mode, old_blob, new_blob, status)) + b"\0" + path + b"\0"


class EligibilityTests(unittest.TestCase):
    def test_exact_three_and_valid_subset(self) -> None:
        self.assertTrue(eligible_raw(b"".join(record(p) for p in sorted(PILOT_PATHS))))
        for path in PILOT_PATHS:
            self.assertTrue(eligible_raw(record(path)))

    def test_mixed_changes_remain_full(self) -> None:
        good = record(sorted(PILOT_PATHS)[0])
        mixed = [
            b"apps/designer/src/unproved.cpp",
            b"apps/designer/tests/unproved.cpp",
            b"apps/designer/qml/components/industrial/HyIndustrialMetricCardRuntime.qml",
            b"resources.qrc",
            b"apps/designer/CMakeLists.txt",
            b"CMakeLists.txt",
            b"src/runtime/runtime_native/RuntimeActivation.cpp",
            b"tests/unit/test_runtime_package_vertical.cpp",
            b".github/documentation-restructuring/migration-ledger-index.csv",
            b".github/workflows/ci.yml",
            b".github/actions/setup-mingw-openssl/action.yml",
            b"tools/ci/designer_scope_gate.py",
            b"docs/unknown.md",
            b"apps/designer/src/projectdocumentcontroller.cpp\n",
            b"Apps/designer/src/projectdocumentcontroller.cpp",
        ]
        for path in mixed:
            with self.subTest(path=path):
                self.assertFalse(eligible_raw(good + record(path)))

    def test_nonordinary_or_malformed_diff_remains_full(self) -> None:
        path = sorted(PILOT_PATHS)[0]
        good = record(path)
        cases = [
            record(path, status=b"A", old_mode=b"000000", old_blob=b"0" * 40),
            record(path, status=b"D", new_mode=b"000000", new_blob=b"0" * 40),
            record(path, status=b"R100") + b"other\0",
            record(path, status=b"C100") + b"other\0",
            record(path, new_mode=b"100755"),
            record(path, new_mode=b"120000"),
            record(path, status=b"T", new_mode=b"120000"),
            record(path, old_blob=b"0" * 40),
            record(path, new_blob=b"1" * 40),
            record(path, new_blob=b"bad"),
            good + good,
            good[:-1],
            b":100644 100644 M\0" + path + b"\0",
            b"",
        ]
        for index, raw in enumerate(cases):
            with self.subTest(index=index):
                self.assertFalse(eligible_raw(raw))

    def test_event_ref_or_git_failures_remain_full(self) -> None:
        base, head = "1" * 40, "2" * 40
        for event, ref in [("pull_request", "main"), ("push", "develop"),
                           ("workflow_dispatch", "develop"), ("schedule", "develop")]:
            with self.subTest(event=event, ref=ref):
                self.assertFalse(eligible_revision(event, ref, base, head))
        self.assertFalse(eligible_revision("pull_request", "develop", "bad", head))
        with patch("designer_scope_gate.subprocess.run",
                   side_effect=subprocess.CalledProcessError(1, ["git", "merge-base"])):
            self.assertFalse(eligible_revision("pull_request", "develop", base, head))
        with patch("designer_scope_gate.subprocess.run"), patch(
                "designer_scope_gate.subprocess.check_output",
                side_effect=subprocess.CalledProcessError(2, ["git", "diff"])):
            self.assertFalse(eligible_revision("pull_request", "develop", base, head))
        with patch("designer_scope_gate.subprocess.run", side_effect=OSError("git unavailable")):
            self.assertFalse(eligible_revision("pull_request", "develop", base, head))

    def test_real_git_graph_modification_and_non_ancestor(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            def git(*args: str) -> str:
                return subprocess.check_output(["git", *args], cwd=root,
                                               stderr=subprocess.DEVNULL, text=True).strip()
            git("init", "-q")
            git("config", "user.name", "scope-test")
            git("config", "user.email", "scope-test@example.invalid")
            for name in PILOT_PATHS:
                p = root / name.decode()
                p.parent.mkdir(parents=True, exist_ok=True)
                p.write_text("original\n", encoding="utf-8")
            git("add", ".")
            git("commit", "-qm", "base")
            base = git("rev-parse", "HEAD")
            for name in PILOT_PATHS:
                (root / name.decode()).write_text("modified\n", encoding="utf-8")
            git("commit", "-qam", "three ordinary modifications")
            head = git("rev-parse", "HEAD")
            self.assertTrue(eligible_revision("pull_request", "develop", base, head, root))
            (root / "CMakeLists.txt").write_text("build change\n", encoding="utf-8")
            git("add", ".")
            git("commit", "-qm", "mixed build change")
            mixed = git("rev-parse", "HEAD")
            self.assertFalse(eligible_revision("pull_request", "develop", base, mixed, root))
            git("checkout", "-q", "--detach", base)
            (root / sorted(PILOT_PATHS)[0].decode()).write_text("other branch\n", encoding="utf-8")
            git("commit", "-qam", "divergent")
            divergent = git("rev-parse", "HEAD")
            self.assertFalse(eligible_revision("pull_request", "develop", head, divergent, root))


def plan(designer: bool = False, docs: bool = False, manual: bool = False) -> dict[str, str]:
    values = {
        "RUN_BUILD": "false" if docs else "true",
        "DOCS_ONLY": "true" if docs else "false",
        "DESIGNER_ONLY": "true" if designer else "false",
        "QT_SCOPES": json.dumps(DESIGNER_QT if designer else FULL_QT),
        "EVENT_NAME": "workflow_dispatch" if manual else "pull_request",
        "BASE_REF": "" if manual else "develop",
        "FULL_MATRIX_INPUT": "true" if manual else "",
        "CLASSIFY_RESULT": "success", "LIGHT_RESULT": "success",
        "LINUX_QT_RESULT": "skipped" if docs else "success",
        "MSVC_QT_RESULT": "skipped" if docs else "success",
        "MINGW_QT_RESULT": "skipped" if docs else "success",
        "LINUX_STD_RESULT": "skipped" if designer or docs else "success",
        "WINDOWS_STD_RESULT": "skipped" if designer or docs else "success",
        "FULL_PLATFORM_RESULT": "success" if manual else "skipped",
    }
    return values


class VerdictTests(unittest.TestCase):
    def test_expected_exact_plans(self) -> None:
        for values in (plan(), plan(designer=True), plan(docs=True), plan(manual=True)):
            with self.subTest(values=values):
                self.assertEqual(verify_scope_results(values), [])

    def test_any_required_result_missing_skipped_failed_or_cancelled(self) -> None:
        for values in (plan(), plan(designer=True), plan(docs=True), plan(manual=True)):
            for key, expected in values.items():
                if not key.endswith("_RESULT") or expected != "success":
                    continue
                for outcome in ("skipped", "failure", "cancelled", ""):
                    with self.subTest(key=key, outcome=outcome):
                        self.assertTrue(verify_scope_results(dict(values, **{key: outcome})))

    def test_unexpected_skip_or_execution_of_omitted_groups(self) -> None:
        for values in (plan(designer=True), plan(docs=True), plan()):
            for key, expected in values.items():
                if key.endswith("_RESULT") and expected == "skipped":
                    for outcome in ("success", "failure", "cancelled", ""):
                        self.assertTrue(verify_scope_results(dict(values, **{key: outcome})))

    def test_reduced_scope_cannot_appear_for_other_events(self) -> None:
        for extra in ({"BASE_REF": "main"}, {"EVENT_NAME": "push"},
                      {"EVENT_NAME": "workflow_dispatch", "FULL_MATRIX_INPUT": "true"},
                      {"EVENT_NAME": "schedule"}, {"FULL_MATRIX_INPUT": "true"}):
            self.assertTrue(verify_scope_results(dict(plan(designer=True), **extra)))

    def test_missing_or_truncated_matrix_and_invalid_outputs_fail(self) -> None:
        for values in (plan(), plan(designer=True)):
            for scopes in ("", "[]", '["desktop-core"]', '["designer","desktop-core"]', "null"):
                self.assertTrue(verify_scope_results(dict(values, QT_SCOPES=scopes)))
            self.assertTrue(verify_scope_results(dict(values, RUN_BUILD="")))
            self.assertTrue(verify_scope_results(dict(values, RUN_BUILD=values["DOCS_ONLY"])))
            self.assertTrue(verify_scope_results(dict(values, DESIGNER_ONLY="invalid")))


class WorkflowBindingTests(unittest.TestCase):
    root = Path(__file__).resolve().parents[2]

    def workflow(self) -> str:
        return (self.root / ".github/workflows/ci.yml").read_text(encoding="utf-8")

    def job(self, workflow: str, name: str) -> str:
        match = re.search(rf"(?ms)^  {re.escape(name)}:\n(.*?)(?=^  [a-z][a-z0-9-]*:\n|\Z)", workflow)
        self.assertIsNotNone(match, name)
        return match.group(1)

    def test_actual_workflow_is_bound_to_scope_plan_and_base_gate(self) -> None:
        workflow = self.workflow()
        classify = self.job(workflow, "classify")
        self.assertIn('git show "$base:tools/ci/designer_scope_gate.py"', classify)
        self.assertIn('python -B "$trusted_gate" eligibility', classify)
        self.assertNotIn("tools/ci/classify_changes.py", workflow)
        for name in ("build-linux", "build-windows-msvc", "build-windows-mingw"):
            block = self.job(workflow, name)
            # Exact existing dependency and common nonempty scope output, no
            # cell-specific job if or continue-on-error to manufacture success.
            self.assertIn("    needs: [classify, light-check]", block)
            self.assertIn("    if: needs.classify.outputs.run_build == 'true'\n", block)
            self.assertIn("    strategy:\n      fail-fast: false\n      matrix:\n"
                          "        scope: ${{ fromJSON(needs.classify.outputs.qt_scopes) }}", block)
            self.assertNotIn("continue-on-error:", block)
            self.assertNotRegex(block, r"(?m)^    if:.*matrix")
            verify = re.search(r"(?ms)^      - name: Run unified CI pipeline .*?(?=^      - name:|\Z)", block)
            self.assertIsNotNone(verify, name)
            self.assertNotRegex(verify.group(0), r"(?m)^        if:")
            self.assertIn("verify --scope ${{ matrix.scope }}", verify.group(0))
        self.assertEqual(workflow.count("scope: ${{ fromJSON(needs.classify.outputs.qt_scopes) }}"), 3)
        for name in ("build-linux-stdcxx", "build-windows-stdcxx"):
            block = self.job(workflow, name)
            self.assertIn("    needs: [classify, light-check]", block)
            self.assertIn("    if: needs.classify.outputs.run_build == 'true' && "
                          "needs.classify.outputs.designer_only == 'false'\n", block)
            self.assertIn("        scope: [backend-local, gateway-dev]\n", block)
            self.assertNotIn("continue-on-error:", block)
        self.assertIn("        platform: [win-msvc, win-mingw]",
                      self.job(workflow, "build-windows-stdcxx"))
        self.assertIn("    if: github.event_name == 'workflow_dispatch' && inputs.full_matrix == true",
                      self.job(workflow, "build-full-platform"))
        verdict = self.job(workflow, "scope-verdict")
        self.assertIn("    name: CI scope verdict", verdict)
        self.assertIn("    if: ${{ always() }}", verdict)
        self.assertIn("    needs: [classify, light-check, build-linux, build-windows-msvc, "
                      "build-windows-mingw, build-linux-stdcxx, build-windows-stdcxx, "
                      "build-full-platform]", verdict)
        self.assertIn("python -B tools/ci/designer_scope_gate.py verdict", verdict)
        for group in ("classify", "light-check", "build-linux", "build-windows-msvc",
                      "build-windows-mingw", "build-linux-stdcxx",
                      "build-windows-stdcxx", "build-full-platform"):
            self.assertIn(f"needs.{group}.result", verdict)

    def test_actual_classify_shell_uses_only_trusted_base_eligibility(self) -> None:
        # Replay the real workflow's Bash step; no second classifier/test copy.
        block = self.job(self.workflow(), "classify")
        script = textwrap.dedent(block.split("        run: |\n", 1)[1])
        gate_source = (self.root / "tools/ci/designer_scope_gate.py").read_bytes()
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            def git(*args: str) -> str:
                return subprocess.check_output(["git", *args], cwd=root,
                                               stderr=subprocess.DEVNULL, text=True).strip()
            git("init", "-q")
            git("config", "user.name", "scope-test")
            git("config", "user.email", "scope-test@example.invalid")
            git("config", "commit.gpgsign", "false")
            for name in PILOT_PATHS:
                path = root / name.decode()
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text("original\n", encoding="utf-8")
            git("add", ".")
            git("commit", "-qm", "old baseline without eligibility")
            old = git("rev-parse", "HEAD")
            gate = root / "tools/ci/designer_scope_gate.py"
            gate.parent.mkdir(parents=True, exist_ok=True)
            gate.write_bytes(gate_source)
            git("add", ".")
            git("commit", "-qm", "governance rollout")
            trusted = git("rev-parse", "HEAD")

            def replay(base: str, head: str, event: str = "pull_request",
                       base_ref: str = "develop", manual: str = "false") -> dict[str, str]:
                replacements = {
                    "github.event_name": event, "github.base_ref": base_ref,
                    "github.event.pull_request.base.sha": base,
                    "github.event.pull_request.head.sha": head,
                    "github.event.before": base, "github.sha": head,
                    "inputs.full_matrix": manual,
                }
                body = script
                for key, value in replacements.items():
                    body = body.replace("${{ " + key + " }}", value)
                self.assertNotIn("${{", body)
                output = root / "github-output.txt"
                output.unlink(missing_ok=True)
                env = dict(os.environ, GITHUB_OUTPUT=str(output))
                subprocess.run(["bash", "-c", body], cwd=root, env=env, check=True,
                               stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
                return dict(line.split("=", 1) for line in output.read_text().splitlines())

            rollout = replay(old, trusted)
            self.assertEqual(rollout["run_build"], "true")
            self.assertEqual(rollout["designer_only"], "false")
            self.assertEqual(json.loads(rollout["qt_scopes"]), FULL_QT)

            for name in PILOT_PATHS:
                (root / name.decode()).write_text("modified\n", encoding="utf-8")
            git("commit", "-qam", "ordinary narrow PR")
            good = git("rev-parse", "HEAD")
            narrow = replay(trusted, good)
            self.assertEqual(narrow["designer_only"], "true")
            self.assertEqual(narrow["run_build"], "true")
            self.assertEqual(json.loads(narrow["qt_scopes"]), DESIGNER_QT)
            # Same paths outside the approved event/ref retain full matrix.
            for event, ref in (("push", ""), ("pull_request", "main"), ("workflow_dispatch", "")):
                with self.subTest(event=event, ref=ref):
                    full = replay(trusted, good, event=event, base_ref=ref)
                    self.assertEqual(full["designer_only"], "false")
                    self.assertEqual(json.loads(full["qt_scopes"]), FULL_QT)

            # A PR may replace the head script to lie, but the base script sees
            # an unknown changed path and denies the optimization.
            gate.write_text("print('designer-only')\n", encoding="utf-8")
            git("commit", "-qam", "untrusted head eligibility")
            bad = git("rev-parse", "HEAD")
            self.assertEqual(replay(trusted, bad)["designer_only"], "false")

            # The local CI Action path is executable build configuration, not
            # a docs-only mutation under the generic .github/ whitelist.
            git("checkout", "-q", "--detach", trusted)
            action = root / ".github/actions/setup-mingw-openssl/action.yml"
            action.parent.mkdir(parents=True)
            action.write_text("name: changed action\n", encoding="utf-8")
            git("add", ".github")
            git("commit", "-qm", "CI action change")
            ci_action = replay(trusted, git("rev-parse", "HEAD"))
            self.assertEqual(ci_action["run_build"], "true")
            self.assertEqual(ci_action["designer_only"], "false")

            # Existing pure docs-only and manual full behavior remain intact.
            git("checkout", "-q", "--detach", trusted)
            (root / "docs").mkdir()
            (root / "docs/overview.md").write_text("docs only\n", encoding="utf-8")
            git("add", "docs")
            git("commit", "-qm", "docs only")
            docs = git("rev-parse", "HEAD")
            self.assertEqual(replay(trusted, docs)["run_build"], "false")
            self.assertEqual(replay(trusted, docs, event="workflow_dispatch",
                                    base_ref="", manual="true")["run_build"], "true")


if __name__ == "__main__":
    unittest.main()
