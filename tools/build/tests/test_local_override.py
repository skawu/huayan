"""Local override loading and validation tests."""

import json
from pathlib import Path

import pytest

from huayan_build import config as config_mod
from huayan_build.errors import BuildError, BuildErrorCode
from huayan_build.local_override import load_local_override

REPO_ROOT = Path(__file__).resolve().parents[3]


def _repo_with_override(tmp_path: Path, payload) -> config_mod.Repository:
    repo = config_mod.Repository(REPO_ROOT)
    override_file = tmp_path / "build.local.json"
    override_file.write_text(json.dumps(payload), encoding="utf-8")
    repo.local_override = override_file
    return repo


def test_no_override(tmp_path):
    repo = config_mod.Repository(REPO_ROOT)
    repo.local_override = tmp_path / "absent.json"
    ov = load_local_override(repo)
    assert ov.present is False


def test_valid_override(tmp_path):
    repo = _repo_with_override(
        tmp_path,
        {
            "kitSelector": "msvc2022_64",
            "qt": {"prefix": "C:/Qt/6.8.3/msvc2022_64", "version": "6.8.3"},
            "compiler": {"cxx": "C:/VS/cl.exe", "c": "C:/VS/cl.exe"},
        },
    )
    ov = load_local_override(repo)
    assert ov.present is True
    assert ov.kit_selector == "msvc2022_64"
    assert ov.qt_prefix == "C:/Qt/6.8.3/msvc2022_64"


def test_invalid_override_rejected(tmp_path):
    repo = _repo_with_override(tmp_path, {"kitSelector": 123})  # wrong type
    with pytest.raises(BuildError) as exc:
        load_local_override(repo)
    assert exc.value.code is BuildErrorCode.CONFIG_INVALID


def test_override_extra_property_rejected(tmp_path):
    repo = _repo_with_override(tmp_path, {"unexpected": True})
    with pytest.raises(BuildError) as exc:
        load_local_override(repo)
    assert exc.value.code is BuildErrorCode.CONFIG_INVALID
