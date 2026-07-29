"""Configuration loading tests."""

from pathlib import Path

from huayan_build import config as config_mod
from huayan_build.errors import BuildError, BuildErrorCode

REPO_ROOT = Path(__file__).resolve().parents[3]


def _repo():
    return config_mod.Repository(REPO_ROOT)


def test_load_build_system():
    cfg = config_mod.load_build_system(_repo())
    assert cfg.required_qt_version == "6.8.3"
    assert cfg.generator == "Ninja"
    assert "dev" in cfg.recipes
    assert cfg.kit_policy.windows_preferred_kits == ["mingw_64", "msvc2022_64"]


def test_recipe_lookup():
    cfg = config_mod.load_build_system(_repo())
    r = cfg.recipe("dev")
    assert r.scope == "desktop-core"
    assert r.pipeline == "dev"
    assert r.build_type == "Debug"


def test_recipe_not_found():
    cfg = config_mod.load_build_system(_repo())
    try:
        cfg.recipe("does-not-exist")
        assert False, "expected BuildError"
    except BuildError as exc:
        assert exc.code is BuildErrorCode.RECIPE_NOT_FOUND


def test_load_all_scopes():
    scopes = config_mod.load_all_scopes(_repo())
    assert set(scopes) == {
        "runtime-minimal",
        "designer",
        "desktop-core",
        "backend-local",
        "gateway-dev",
        "full-platform",
    }


def test_load_all_pipelines():
    pipes = config_mod.load_all_pipelines(_repo())
    assert set(pipes) == {"dev", "verify", "ci", "nightly", "release"}


def test_scope_qt_usage():
    scopes = config_mod.load_all_scopes(_repo())
    assert scopes["desktop-core"].qt_usage == "required"
    assert scopes["backend-local"].qt_usage == "forbidden"
    assert scopes["full-platform"].qt_usage == "mixed"
