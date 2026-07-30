"""Shared test fixtures: fake probes, fake runners and fake policy objects.

These let the orchestrator unit tests exercise the full discovery and
selection logic without any real Qt installation on the host.
"""

from __future__ import annotations

from pathlib import Path
from typing import Optional

from huayan_build import proc as proc_mod
from huayan_build import qt_kit as qt_kit_mod
from huayan_build.local_override import LocalOverride
from huayan_build.qt_kit import QtKitCandidate


class FakePolicy:
    """Minimal stand-in for the kit policy object."""

    def __init__(
        self,
        windows=("mingw_64", "msvc2022_64"),
        linux=("gcc_64",),
        ambiguity="fail",
        allow_network_bootstrap=False,
    ):
        self.windows_preferred_kits = list(windows)
        self.linux_preferred_kits = list(linux)
        self.ambiguity_policy = ambiguity
        self.allow_network_bootstrap = allow_network_bootstrap


class FakeKitProbe(qt_kit_mod.KitProbe):
    """Returns a fixed list of QtKitCandidate objects."""

    def __init__(self, candidates):
        self._candidates = candidates

    def discover(self, host_os, override):
        return list(self._candidates)


def make_candidate(
    kit_id: str,
    version: str = "6.8.3",
    prefix: str = "/opt/Qt/6.8.3/gcc_64",
    origin: str = "filesystem",
) -> QtKitCandidate:
    cmake_dir = str(Path(prefix) / "lib" / "cmake" / "Qt6")
    return QtKitCandidate(
        kit_id=kit_id,
        qt_version=version,
        qt_prefix=prefix,
        qt_cmake_package_dir=cmake_dir,
        qt_plugins_dir=str(Path(prefix) / "plugins"),
        qt_qml_dir=str(Path(prefix) / "qml"),
        origin=origin,
    )


def fake_runner() -> proc_mod.FakeRunner:
    """A runner returning plausible version strings for every tool."""
    r = proc_mod.FakeRunner()
    r.respond("cmake", proc_mod.CommandResult(args=["cmake"], returncode=0, stdout="cmake version 3.27.0"))
    r.respond("cmake3", proc_mod.CommandResult(args=["cmake3"], returncode=0, stdout="cmake version 3.27.0"))
    r.respond("ninja", proc_mod.CommandResult(args=["ninja"], returncode=0, stdout="1.11.1"))
    r.respond("ninja-build", proc_mod.CommandResult(args=["ninja-build"], returncode=0, stdout="1.11.1"))
    r.respond("g++", proc_mod.CommandResult(args=["g++"], returncode=0, stdout="g++ (GCC) 13.2.0\nCopyright (C) 2023"))
    r.respond("gcc", proc_mod.CommandResult(args=["gcc"], returncode=0, stdout="gcc (GCC) 13.2.0"))
    r.respond("clang++", proc_mod.CommandResult(args=["clang++"], returncode=0, stdout="clang version 17.0.0"))
    r.respond("clang", proc_mod.CommandResult(args=["clang"], returncode=0, stdout="clang version 17.0.0"))
    r.respond("cl.exe", proc_mod.CommandResult(args=["cl.exe"], returncode=0, stdout="Microsoft (R) C/C++ Optimizing Compiler Version 19.38.33133 for x64"))
    r.respond("qtpaths6", proc_mod.CommandResult(args=["qtpaths6"], returncode=0, stdout="/opt/Qt/6.8.3/gcc_64"))
    r.respond("vswhere", proc_mod.CommandResult(args=["vswhere"], returncode=0, stdout="C:\\VS\\2022\\Enterprise"))
    return r


def empty_override() -> LocalOverride:
    return LocalOverride(present=False)


def real_config(repo_root: Path):
    from huayan_build import config as config_mod

    repo = config_mod.Repository(repo_root)
    return config_mod.load_build_system(repo)
