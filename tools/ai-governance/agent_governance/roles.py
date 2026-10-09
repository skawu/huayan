from __future__ import annotations

from dataclasses import dataclass
import json
from pathlib import Path
import re
from typing import Any, Mapping

CATALOG_PATH = ".agents/roles/catalog.json"
MANIFEST_PATH = ".agents/roles/project-role-manifest.json"
CATALOG_SCHEMA = "huayan.role-catalog/v1"
MANIFEST_SCHEMA = "huayan.project-role-manifest/v1"
ROLE_FAMILIES = frozenset({"human", "owner", "executor"})
PROFILE_ID_RE = re.compile(r"^(OWNER|EXECUTOR)\.[A-Z][A-Z0-9._-]*$")
LEGACY_ALIAS_RE = re.compile(r"^HR-[A-Z0-9-]+$")


class RoleModelError(ValueError):
    """Raised when the canonical role model is missing, ambiguous, or invalid."""


@dataclass(frozen=True)
class RoleModel:
    root: Path
    catalog: Mapping[str, Any]
    manifest: Mapping[str, Any]
    profiles: Mapping[str, Mapping[str, Any]]
    aliases: Mapping[str, str]

    @property
    def enabled_profiles(self) -> frozenset[str]:
        return frozenset(
            tuple(self.manifest["owner_profiles"])
            + tuple(self.manifest["executor_profiles"])
        )


def repository_root() -> Path:
    return Path(__file__).resolve().parents[3]


def _resolve_root(root: Path | str | None) -> Path:
    value = repository_root() if root is None else Path(root)
    return value.resolve()


def _read_json(root: Path, relative_path: str) -> dict[str, Any]:
    path = root / relative_path
    try:
        raw = path.read_text(encoding="utf-8")
    except FileNotFoundError as exc:
        raise RoleModelError(f"role model file missing: {relative_path}") from exc
    try:
        value = json.loads(raw)
    except json.JSONDecodeError as exc:
        raise RoleModelError(
            f"role model JSON invalid: {relative_path}:{exc.lineno}:{exc.colno}: {exc.msg}"
        ) from exc
    if not isinstance(value, dict):
        raise RoleModelError(f"role model root must be an object: {relative_path}")
    return value


def _require_text(value: Any, field: str) -> str:
    if not isinstance(value, str) or not value.strip():
        raise RoleModelError(f"{field} must be non-empty text")
    return value.strip()


def _require_string_list(value: Any, field: str) -> list[str]:
    if not isinstance(value, list) or not all(
        isinstance(item, str) and item.strip() for item in value
    ):
        raise RoleModelError(f"{field} must be a string list")
    result = [item.strip() for item in value]
    if len(set(result)) != len(result):
        raise RoleModelError(f"{field} contains duplicates")
    return result


def _validate_catalog(catalog: Mapping[str, Any]) -> tuple[dict[str, Mapping[str, Any]], dict[str, str]]:
    if catalog.get("schema_version") != CATALOG_SCHEMA:
        raise RoleModelError(
            f"unsupported role catalog schema: {catalog.get('schema_version')!r}"
        )
    _require_text(catalog.get("catalog_id"), "catalog_id")

    families = _require_string_list(catalog.get("families"), "families")
    if frozenset(families) != ROLE_FAMILIES:
        raise RoleModelError(
            f"families must be exactly {sorted(ROLE_FAMILIES)!r}"
        )

    raw_profiles = catalog.get("profiles")
    if not isinstance(raw_profiles, list) or not raw_profiles:
        raise RoleModelError("profiles must be a non-empty list")

    profiles: dict[str, Mapping[str, Any]] = {}
    aliases: dict[str, str] = {}
    for index, raw in enumerate(raw_profiles):
        if not isinstance(raw, dict):
            raise RoleModelError(f"profiles[{index}] must be an object")
        profile_id = _require_text(raw.get("profile_id"), f"profiles[{index}].profile_id")
        if not PROFILE_ID_RE.fullmatch(profile_id):
            raise RoleModelError(f"invalid canonical profile id: {profile_id!r}")
        if profile_id in profiles:
            raise RoleModelError(f"duplicate canonical profile id: {profile_id}")

        family = _require_text(raw.get("family"), f"profiles[{index}].family")
        expected_family = "owner" if profile_id.startswith("OWNER.") else "executor"
        if family != expected_family:
            raise RoleModelError(
                f"{profile_id} family must be {expected_family!r}, got {family!r}"
            )
        _require_text(raw.get("display_name"), f"profiles[{index}].display_name")
        authority_domains = _require_string_list(
            raw.get("authority_domains"), f"profiles[{index}].authority_domains"
        )
        capability_domains = _require_string_list(
            raw.get("capability_domains"), f"profiles[{index}].capability_domains"
        )
        kind = _require_text(raw.get("kind"), f"profiles[{index}].kind")
        if kind not in {"built_in", "project_extension"}:
            raise RoleModelError(f"unsupported profile kind for {profile_id}: {kind!r}")
        if not isinstance(raw.get("delegatable_execution"), bool):
            raise RoleModelError(
                f"profiles[{index}].delegatable_execution must be boolean"
            )
        _require_string_list(
            raw.get("non_delegatable_boundaries"),
            f"profiles[{index}].non_delegatable_boundaries",
        )
        legacy_aliases = _require_string_list(
            raw.get("legacy_aliases"), f"profiles[{index}].legacy_aliases"
        )

        if family == "owner" and not authority_domains:
            raise RoleModelError(f"Owner profile lacks authority domain: {profile_id}")
        if family == "executor" and authority_domains:
            raise RoleModelError(
                f"Executor profile must not own semantic authority domains: {profile_id}"
            )
        if family == "executor" and not capability_domains:
            raise RoleModelError(f"Executor profile lacks capability domain: {profile_id}")

        profiles[profile_id] = raw
        for alias in legacy_aliases:
            if not LEGACY_ALIAS_RE.fullmatch(alias):
                raise RoleModelError(f"invalid legacy alias: {alias!r}")
            if alias in profiles:
                raise RoleModelError(f"legacy alias collides with profile id: {alias}")
            previous = aliases.get(alias)
            if previous is not None and previous != profile_id:
                raise RoleModelError(
                    f"legacy alias collision: {alias} -> {previous} and {profile_id}"
                )
            aliases[alias] = profile_id

    for profile_id in profiles:
        if profile_id in aliases:
            raise RoleModelError(f"canonical profile collides with legacy alias: {profile_id}")
    return profiles, aliases


def _validate_manifest(
    manifest: Mapping[str, Any], profiles: Mapping[str, Mapping[str, Any]]
) -> None:
    if manifest.get("schema_version") != MANIFEST_SCHEMA:
        raise RoleModelError(
            f"unsupported project role manifest schema: {manifest.get('schema_version')!r}"
        )
    _require_text(manifest.get("manifest_id"), "manifest_id")
    version = manifest.get("manifest_version")
    if not isinstance(version, int) or isinstance(version, bool) or version < 1:
        raise RoleModelError("manifest_version must be an integer >= 1")
    _require_text(manifest.get("project_id"), "project_id")

    owner_profiles = _require_string_list(
        manifest.get("owner_profiles"), "owner_profiles"
    )
    executor_profiles = _require_string_list(
        manifest.get("executor_profiles"), "executor_profiles"
    )
    if not owner_profiles:
        raise RoleModelError("owner_profiles must not be empty")
    if not executor_profiles:
        raise RoleModelError("executor_profiles must not be empty")

    enabled = set(owner_profiles) | set(executor_profiles)
    if len(enabled) != len(owner_profiles) + len(executor_profiles):
        raise RoleModelError("a profile cannot be both Owner and Executor")

    for profile_id in owner_profiles:
        profile = profiles.get(profile_id)
        if profile is None:
            raise RoleModelError(f"manifest references unknown Owner profile: {profile_id}")
        if profile.get("family") != "owner":
            raise RoleModelError(f"manifest Owner profile has wrong family: {profile_id}")
    for profile_id in executor_profiles:
        profile = profiles.get(profile_id)
        if profile is None:
            raise RoleModelError(f"manifest references unknown Executor profile: {profile_id}")
        if profile.get("family") != "executor":
            raise RoleModelError(f"manifest Executor profile has wrong family: {profile_id}")

    required_domains = _require_string_list(
        manifest.get("required_authority_domains"), "required_authority_domains"
    )
    if not required_domains:
        raise RoleModelError("required_authority_domains must not be empty")
    accountable = manifest.get("accountable_owners")
    if not isinstance(accountable, dict):
        raise RoleModelError("accountable_owners must be an object")
    if set(accountable) != set(required_domains):
        missing = sorted(set(required_domains) - set(accountable))
        extra = sorted(set(accountable) - set(required_domains))
        raise RoleModelError(
            f"accountable_owners coverage mismatch: missing={missing}, extra={extra}"
        )

    domain_owners: dict[str, list[str]] = {domain: [] for domain in required_domains}
    for owner in owner_profiles:
        declared_domains = set(profiles[owner].get("authority_domains") or [])
        for domain in required_domains:
            if domain in declared_domains:
                domain_owners[domain].append(owner)

    for domain in required_domains:
        declarers = domain_owners[domain]
        if len(declarers) != 1:
            raise RoleModelError(
                f"authority domain {domain!r} must have exactly one enabled Owner declarer; "
                f"got {declarers!r}"
            )
        raw_owner = accountable[domain]
        owner = _require_text(raw_owner, f"accountable_owners.{domain}")
        if owner not in owner_profiles:
            raise RoleModelError(
                f"authority domain {domain!r} maps to disabled/non-Owner profile {owner!r}"
            )
        if owner != declarers[0]:
            raise RoleModelError(
                f"authority domain {domain!r} accountable Owner {owner!r} does not match "
                f"the unique enabled declarer {declarers[0]!r}"
            )

    extensions = _require_string_list(
        manifest.get("project_extensions"), "project_extensions"
    )
    for profile_id in extensions:
        if profile_id not in enabled:
            raise RoleModelError(
                f"project extension is not enabled by the manifest: {profile_id}"
            )
        if profiles[profile_id].get("kind") != "project_extension":
            raise RoleModelError(
                f"project_extensions contains non-extension profile: {profile_id}"
            )

    normalization_version = manifest.get("legacy_alias_normalization_version")
    if (
        not isinstance(normalization_version, int)
        or isinstance(normalization_version, bool)
        or normalization_version < 1
    ):
        raise RoleModelError("legacy_alias_normalization_version must be an integer >= 1")

    accepted_basis = manifest.get("accepted_basis")
    if not isinstance(accepted_basis, dict) or not accepted_basis:
        raise RoleModelError("accepted_basis must be a non-empty object")
    for key, value in accepted_basis.items():
        _require_text(key, "accepted_basis key")
        _require_text(value, f"accepted_basis.{key}")


def load_role_model(root: Path | str | None = None) -> RoleModel:
    repo_root = _resolve_root(root)
    catalog = _read_json(repo_root, CATALOG_PATH)
    manifest = _read_json(repo_root, MANIFEST_PATH)
    profiles, aliases = _validate_catalog(catalog)
    _validate_manifest(manifest, profiles)
    return RoleModel(
        root=repo_root,
        catalog=catalog,
        manifest=manifest,
        profiles=profiles,
        aliases=aliases,
    )


def validate_role_model(root: Path | str | None = None) -> RoleModel:
    """Load and fail closed on any Catalog/Manifest inconsistency."""
    return load_role_model(root)


def normalize_role_id(
    role_id: str, *, model: RoleModel | None = None, root: Path | str | None = None
) -> str:
    value = _require_text(role_id, "role_id")
    active = model or load_role_model(root)
    if value in active.profiles:
        return value
    alias = active.aliases.get(value)
    if alias is not None:
        return alias
    if value.startswith("HR-"):
        raise RoleModelError(f"unknown legacy role alias: {value}")
    raise RoleModelError(f"unknown role profile id: {value}")


def role_family(
    role_or_profile: str,
    *,
    model: RoleModel | None = None,
    root: Path | str | None = None,
) -> str:
    value = _require_text(role_or_profile, "role_or_profile")
    family = value.lower()
    if family in ROLE_FAMILIES:
        return family
    active = model or load_role_model(root)
    profile_id = normalize_role_id(value, model=active)
    return str(active.profiles[profile_id]["family"])


def is_enabled_profile(
    profile_id: str,
    *,
    model: RoleModel | None = None,
    root: Path | str | None = None,
) -> bool:
    active = model or load_role_model(root)
    try:
        canonical = normalize_role_id(profile_id, model=active)
    except RoleModelError:
        return False
    return canonical in active.enabled_profiles


def accountable_owner(
    authority_domain: str,
    *,
    model: RoleModel | None = None,
    root: Path | str | None = None,
) -> str:
    domain = _require_text(authority_domain, "authority_domain")
    active = model or load_role_model(root)
    owners = active.manifest.get("accountable_owners")
    if not isinstance(owners, dict) or domain not in owners:
        raise RoleModelError(f"required authority domain has no accountable Owner: {domain}")
    owner = normalize_role_id(str(owners[domain]), model=active)
    if role_family(owner, model=active) != "owner" or owner not in active.enabled_profiles:
        raise RoleModelError(f"invalid accountable Owner for domain {domain}: {owner}")
    return owner


def enabled_owner_profiles(
    *, model: RoleModel | None = None, root: Path | str | None = None
) -> tuple[str, ...]:
    active = model or load_role_model(root)
    return tuple(active.manifest["owner_profiles"])


def enabled_executor_profiles(
    *, model: RoleModel | None = None, root: Path | str | None = None
) -> tuple[str, ...]:
    active = model or load_role_model(root)
    return tuple(active.manifest["executor_profiles"])


def legacy_aliases(
    *, model: RoleModel | None = None, root: Path | str | None = None
) -> dict[str, str]:
    active = model or load_role_model(root)
    return dict(active.aliases)
