"""Huayan unified build orchestrator package.

This package implements the single Python orchestration layer that sits
between the public ``build.cmd`` entry and CMake/CTest/CPack. It is
responsible for environment discovery, configuration resolution, stage
scheduling, failure classification and report generation. It never replaces
CMake as the build / test / install / package fact source.
"""

from . import errors
from . import config
from . import repo
from . import qt_kit
from . import orchestrator

__all__ = ["errors", "config", "repo", "qt_kit", "orchestrator"]

__version__ = "1.0.0"
