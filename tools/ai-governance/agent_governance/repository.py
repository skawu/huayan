from __future__ import annotations

from fnmatch import fnmatch
from pathlib import Path
from typing import Iterable, Iterator


TEXT_EXTENSIONS = {
    ".md", ".txt", ".json", ".yaml", ".yml", ".py", ".ps1", ".sh", ".cmd",
    ".bat", ".cmake", ".toml",
}
DEFAULT_SKIP_PARTS = {
    ".git", "build", "dist", "__pycache__", ".pytest_cache", "node_modules",
}


def normalize_path(path: str | Path) -> str:
    return str(path).replace("\\", "/").lstrip("./")


def resolve_repo_path(root: Path, value: str | Path) -> Path:
    candidate = Path(value)
    if candidate.is_absolute() or ".." in candidate.parts:
        raise ValueError(f"path must be repository-relative without '..': {value}")
    resolved = (root / candidate).resolve(strict=False)
    try:
        resolved.relative_to(root.resolve(strict=False))
    except ValueError as exc:
        raise ValueError(f"path escapes repository root: {value}") from exc
    return resolved


def read_text(path: Path) -> str:
    return path.read_text(encoding="utf-8-sig")


def is_text_path(path: Path) -> bool:
    return path.name in {"AGENTS.md", "README.md"} or path.suffix.lower() in TEXT_EXTENSIONS


def iter_files(root: Path, roots: Iterable[str | Path], *, include_archives: bool = False) -> Iterator[Path]:
    seen: set[Path] = set()
    for value in roots:
        path = resolve_repo_path(root, value)
        if not path.exists():
            continue
        candidates = [path] if path.is_file() else path.rglob("*")
        for candidate in candidates:
            if not candidate.is_file() or not is_text_path(candidate):
                continue
            relative = candidate.relative_to(root)
            if any(part in DEFAULT_SKIP_PARTS for part in relative.parts):
                continue
            if not include_archives and "archive" in relative.parts:
                continue
            resolved = candidate.resolve(strict=False)
            if resolved not in seen:
                seen.add(resolved)
                yield candidate


def path_matches(path: str | Path, patterns: Iterable[str]) -> bool:
    value = normalize_path(path)
    return any(fnmatch(value, pattern) for pattern in patterns)
