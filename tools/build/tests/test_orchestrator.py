"""Orchestrator command and pipeline execution tests (no real Qt)."""

import shutil
from pathlib import Path

from huayan_build import config as config_mod
from huayan_build import orchestrator as orch
from huayan_build import proc as proc_mod
from huayan_build.qt_kit import QtKitCandidate

from fixtures import FakeKitProbe, fake_runner, make_candidate, real_config, empty_override

REPO_ROOT = Path(__file__).resolve().parents[3]


class SmartFakeRunner(proc_mod.FakeRunner):
    """A runner that materialises install/package artifacts so smoke stages pass."""

    def __init__(self, fail_configure: bool = False):
        super().__init__()
        inner = fake_runner()
        self.responses = inner.responses
        self.default = inner.default
        self.fail_configure = fail_configure

    def run(self, args, cwd=None, env=None, timeout=None, capture=True):
        a = [str(x) for x in args]
        if "--preset" in a:
            if self.fail_configure:
                return proc_mod.CommandResult(a, returncode=1, stderr="configure failed")
            return proc_mod.CommandResult(a, returncode=0)
        if "--install" in a and "--prefix" in a:
            idx = a.index("--prefix")
            prefix = Path(a[idx + 1])
            (prefix / "bin").mkdir(parents=True, exist_ok=True)
            (prefix / "bin" / "hy-dummy").write_text("", encoding="utf-8")
            return proc_mod.CommandResult(a, returncode=0)
        if "cpack" in Path(a[0]).name:
            pkg_dir = Path(env["CPACK_PACKAGE_DIRECTORY"]) if env and "CPACK_PACKAGE_DIRECTORY" in env else None
            if pkg_dir:
                pkg_dir.mkdir(parents=True, exist_ok=True)
                (pkg_dir / "Huayan-Linux.tar.gz").write_text("", encoding="utf-8")
            return proc_mod.CommandResult(a, returncode=0)
        if "ctest" in Path(a[0]).name:
            return proc_mod.CommandResult(a, returncode=0)
        return super().run(a, cwd=cwd, env=env, timeout=timeout, capture=capture)


def _gcc_probe():
    return FakeKitProbe([make_candidate("gcc_64", prefix="/opt/Qt/6.8.3/gcc_64")])


def test_resolve_dev_with_fakes():
    o = orch.Orchestrator(SmartFakeRunner(), _gcc_probe())
    ctx = o.resolve("dev")
    assert ctx.scope.name == "desktop-core"
    assert ctx.toolchain.kit_id == "gcc_64"
    assert ctx.preset["configurePresets"][0]["name"] == "huayan-dev"


def test_doctor_ok_with_fakes():
    rc = orch.run_doctor("dev", runner=SmartFakeRunner(), probe=_gcc_probe())
    assert rc == 0


def test_env_ok():
    rc = orch.run_env("dev", runner=SmartFakeRunner(), probe=_gcc_probe())
    assert rc == 0


def test_explain_ok():
    rc = orch.run_explain("dev", runner=SmartFakeRunner(), probe=_gcc_probe())
    assert rc == 0


def test_pipeline_success():
    rc = orch.run_pipeline("dev", runner=SmartFakeRunner(), probe=_gcc_probe())
    assert rc == 0
    latest = REPO_ROOT / "build" / "reports" / "latest.json"
    assert latest.exists()


def test_pipeline_configure_failure():
    rc = orch.run_pipeline("dev", runner=SmartFakeRunner(fail_configure=True), probe=_gcc_probe())
    assert rc == 1
    latest = REPO_ROOT / "build" / "reports" / "latest.json"
    assert latest.exists()


def test_report_missing_returns_1():
    latest = REPO_ROOT / "build" / "reports" / "latest.json"
    if latest.exists():
        latest.unlink()
    rc = orch.run_report()
    assert rc == 1


def test_resolve_missing_recipe():
    o = orch.Orchestrator(SmartFakeRunner(), _gcc_probe())
    try:
        o.resolve("nope")
        assert False
    except Exception:
        pass
