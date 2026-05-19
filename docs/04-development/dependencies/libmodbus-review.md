# libmodbus Dependency Review

> Status: draft
> Target version: V0.0.0.1
> Related issue: #346
> Scope: `third_party/libmodbus` license, version pin, link mode, release obligations

This document records the dependency review for the `third_party/libmodbus` Git submodule used by Huayan / OpenHuayan protocol integration work.

## 1. Dependency Record

| Field | Value |
| --- | --- |
| Dependency | libmodbus |
| Repository path | `third_party/libmodbus` |
| Upstream | `https://github.com/stephane/libmodbus` |
| Integration method | Git submodule |
| Version | `v3.1.12` |
| Submodule commit | `9af6c16074df566551bca0a7c37443e48f216289` |
| License | LGPL-2.1-or-later |
| Category | Optional protocol dependency / runtime dependency when Modbus support is enabled |
| Used by | Modbus TCP / Modbus protocol adapter work |
| Current CMake integration | Top-level `add_subdirectory(third_party/libmodbus)` |
| Release package status | Must be reviewed before packaging |
| Owner Gate required now | No |
| Owner Gate required later | Yes, if static-link packaging or license obligations cannot be satisfied |

## 2. Evidence

The current repository state records the submodule in `.gitmodules`:

```text
[submodule "third_party/libmodbus"]
	path = third_party/libmodbus
	url = https://github.com/stephane/libmodbus
```

The historical merge commit that introduced the dependency records:

```text
feat(deps): add libmodbus v3.1.12 as git submodule
Subproject commit 9af6c16074df566551bca0a7c37443e48f216289
```

The repository also contains `third_party/LICENSES` with:

```text
third_party/libmodbus - libmodbus v3.1.12 - LGPL-2.1-or-later - https://github.com/stephane/libmodbus
```

The upstream libmodbus README states that libmodbus is licensed under LGPL v2.1 or later.

## 3. License Assessment

LGPL-2.1-or-later is conditionally acceptable for Huayan only when the project can satisfy the redistribution and user-relinking expectations for the way the library is used.

For Huayan, this means:

- LGPL is not treated as a permissive license.
- Static linking must not be assumed acceptable without a release-specific compliance plan.
- Dynamic linking is preferred if libmodbus is shipped with Huayan packages.
- If libmodbus is bundled, the release package must carry the required upstream license notice.
- Users must not be prevented from replacing or relinking the LGPL-covered library when applicable.
- Any local modifications to libmodbus must be tracked and made available according to LGPL obligations.

This review does not approve all future link or packaging modes. It only records that the current dependency can remain under review while the integration remains controlled.

## 4. Link and Packaging Guidance

### Preferred mode

Use libmodbus as a dynamically linked third-party library or keep it clearly separable from Huayan's Apache-2.0 core.

Preferred release behavior:

1. Register libmodbus in `THIRD-PARTY-NOTICES.md`.
2. Include LGPL license text and upstream attribution when libmodbus is shipped.
3. Document the exact libmodbus version and submodule commit.
4. Document how the shipped library can be replaced or relinked when required.
5. Avoid modifying upstream libmodbus unless the modification and source publication path are documented.

### High-risk mode

Static linking, deeply embedded vendoring, or modifying libmodbus without a source publication plan is high risk.

If a future implementation requires static linking or packaging that prevents replacement/relinking, the task must trigger Owner Gate before release.

## 5. Source Tree and Build Boundary

Current top-level CMake includes:

```cmake
add_subdirectory(third_party/libmodbus)
```

This means libmodbus is part of the build graph. Release reviewers must therefore verify whether the resulting artifacts include libmodbus binaries or linked code.

This review does not change the build graph. It only records the compliance boundary.

## 6. Security and Supply-Chain Notes

Security review should track:

- upstream commit or tag,
- whether the submodule has local modifications,
- known CVEs or advisories before release,
- whether tests exercise libmodbus paths,
- whether Modbus error handling and timeout behavior are safe in Runtime,
- whether logs leak endpoint, unit id, register map, or site configuration details.

Protocol correctness and Runtime behavior remain separate engineering tasks. This dependency review does not validate ModbusAdapter behavior.

## 7. Release Checklist

Before any package that includes libmodbus is released, reviewers must confirm:

- [ ] `third_party/libmodbus` submodule commit is recorded.
- [ ] libmodbus license is listed as LGPL-2.1-or-later.
- [ ] libmodbus is listed in third-party notices.
- [ ] SBOM records include libmodbus if it is built or shipped.
- [ ] release package includes required LGPL notice text if libmodbus is bundled.
- [ ] link mode is documented as dynamic, static, or not shipped.
- [ ] replacement / relinking path is documented where required.
- [ ] local modifications are absent or separately documented.
- [ ] no production Modbus endpoints or register maps are committed in examples.

If any item is unknown, release conclusion must be `NO-GO` or `GO WITH RISKS`, not `GO`.

## 8. Current Review Conclusion

Current status: conditionally acceptable as a reviewed dependency record, not yet release-cleared.

Rationale:

- Upstream and path are known.
- Version and submodule commit are known from the merge record.
- License is LGPL-2.1-or-later.
- Huayan has an existing `third_party/LICENSES` entry.
- Link and packaging obligations still require release-time verification.

Conclusion:

```text
GO WITH RISKS for development use.
NO-GO for release packages until notices, SBOM, link mode, and LGPL redistribution obligations are verified.
```

## 9. Follow-up Tasks

- Keep #346 open until this review PR is merged and source branch cleanup is complete.
- After #353 and #356 merge, cross-link this review from `DEPENDENCY_REVIEW.md`, `THIRD-PARTY-NOTICES.md`, and SBOM records if needed.
- Before release, verify actual build artifacts and link mode on each target platform.
