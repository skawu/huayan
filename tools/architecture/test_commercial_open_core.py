#!/usr/bin/env python3
"""Regression tests for approved COM-01=A; no payment/market service is required."""
import json
import tempfile
import unittest
from pathlib import Path

from validate_boundaries import validate_commercial_open_core


class CommercialOpenCoreTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        self.rules = {
            "excluded_path_names": [".git", "build"],
            "commercial_open_core": {
                "license_file": "LICENSE",
                "core_machine_contracts": [
                    "schemas/project-document.schema.json",
                    "schemas/runtime/runtime-session.schema.json",
                ],
                "runtime_cmake_roots": [
                    "apps/runtime", "src/runtime", "services/hy-service-runtime-engine"
                ],
            },
        }
        (self.root / "LICENSE").write_text(
            "Apache License\nVersion 2.0, January 2004\n", encoding="utf-8"
        )
        self.schema_path = self.root / "schemas/project-document.schema.json"
        self.schema_path.parent.mkdir(parents=True)
        self.schema_path.write_text(json.dumps({
            "type": "object", "properties": {
                "metadata": {"type": "object", "properties": {
                    "id": {"type": "string"}
                }},
                "references": {"type": "array"},
            },
        }), encoding="utf-8")
        self.runtime_schema = self.root / "schemas/runtime/runtime-session.schema.json"
        self.runtime_schema.parent.mkdir(parents=True)
        self.runtime_schema.write_text(json.dumps({
            "type": "object", "properties": {
                "state": {"type": "string"}
            },
        }), encoding="utf-8")
        self.runtime_cmake = self.root / "apps/runtime/CMakeLists.txt"
        self.runtime_cmake.parent.mkdir(parents=True)
        self.runtime_cmake.write_text(
            "target_link_libraries(HuayanRuntime PRIVATE Qt6::Core)\n",
            encoding="utf-8",
        )

    def tearDown(self):
        self.tmp.cleanup()

    def issues(self):
        result = []
        validate_commercial_open_core(self.root, self.rules, result)
        return result

    def test_valid_apache_core_and_local_runtime(self):
        self.assertEqual([], self.issues())

    def test_missing_apache_license_fails_closed(self):
        (self.root / "LICENSE").unlink()
        self.assertTrue(any("LICENSE 缺失" in x for x in self.issues()))

    def test_proprietary_relicensing_of_core_fails(self):
        (self.root / "LICENSE").write_text("All rights reserved", encoding="utf-8")
        self.assertTrue(any("Apache License 2.0" in x for x in self.issues()))

    def test_checkout_fields_cannot_be_added_to_project_document(self):
        schema = json.loads(self.schema_path.read_text(encoding="utf-8"))
        schema["properties"]["metadata"]["properties"]["checkoutSessionId"] = {
            "type": "string"
        }
        self.schema_path.write_text(json.dumps(schema), encoding="utf-8")
        self.assertTrue(any("checkoutSessionId" in x for x in self.issues()))

    def test_payment_and_activation_secrets_cannot_be_in_runtime_contract(self):
        schema = json.loads(self.runtime_schema.read_text(encoding="utf-8"))
        schema["properties"]["paymentId"] = {"type": "string"}
        schema["allOf"] = [{"properties": {
            "activationToken": {"type": "string"},
            "licensePrivateKey": {"type": "string"},
        }}]
        self.runtime_schema.write_text(json.dumps(schema), encoding="utf-8")
        errors = self.issues()
        self.assertTrue(any(all(x in e for x in [
            "paymentId", "activationToken", "licensePrivateKey"
        ]) for e in errors))

    def test_human_readable_discussion_does_not_count_as_field(self):
        schema = json.loads(self.schema_path.read_text(encoding="utf-8"))
        schema["description"] = (
            "Marketplace and checkout are separate services, not core model fields."
        )
        self.schema_path.write_text(json.dumps(schema), encoding="utf-8")
        self.assertEqual([], self.issues())

    def test_runtime_cannot_directly_link_checkout_service(self):
        self.runtime_cmake.write_text(
            "target_link_libraries(HuayanRuntime PRIVATE Qt6::Core HuayanCheckoutClient)\n",
            encoding="utf-8",
        )
        self.assertTrue(any("商业服务链接" in x for x in self.issues()))

    def test_runtime_engine_service_macro_cannot_link_market(self):
        path = self.root / "services/hy-service-runtime-engine/CMakeLists.txt"
        path.parent.mkdir(parents=True)
        path.write_text(
            "huayan_hy_service_executable(hy-service-runtime-engine\n"
            "    SOURCES src/main.cpp\n"
            "    LINK hy_foundation hy-service-marketplace)\n",
            encoding="utf-8",
        )
        self.assertTrue(any("商业服务链接" in x for x in self.issues()))

    def test_runtime_macro_marketplace_source_filename_is_not_a_link(self):
        path = self.root / "services/hy-service-runtime-engine/CMakeLists.txt"
        path.parent.mkdir(parents=True)
        path.write_text(
            "huayan_hy_service_executable(hy-service-runtime-engine\n"
            "    SOURCES src/HuayanMarketplaceClient.cpp\n"
            "    LINK hy_foundation CONFIG config/default.json)\n",
            encoding="utf-8",
        )
        self.assertEqual([], self.issues())

    def test_missing_policy_and_license_still_detected_from_owner_entrypoint(self):
        del self.rules["commercial_open_core"]
        (self.root / "LICENSE").unlink()
        (self.root / "AGENTS.md").write_text("Huayan COM-01=A", encoding="utf-8")
        self.assertTrue(any("开源核心规则缺失" in x for x in self.issues()))

    def test_non_core_marketplace_code_does_not_disable_free_runtime(self):
        market = self.root / "services/hy-marketplace/CMakeLists.txt"
        market.parent.mkdir(parents=True)
        market.write_text(
            "target_link_libraries(HuayanMarketplace PRIVATE HuayanPaymentService)\n",
            encoding="utf-8",
        )
        self.assertEqual([], self.issues())

    def test_cpp_commented_market_link_does_not_count(self):
        self.runtime_cmake.write_text(
            "# target_link_libraries(HuayanRuntime PRIVATE HuayanMarketplaceClient)\n"
            "target_link_libraries(HuayanRuntime PRIVATE Qt6::Core)\n",
            encoding="utf-8",
        )
        self.assertEqual([], self.issues())

    def test_deleting_commercial_guard_fails_closed_for_real_repository(self):
        del self.rules["commercial_open_core"]
        self.assertTrue(any("开源核心规则缺失" in x for x in self.issues()))

    def test_cannot_drop_canonical_project_document_from_scope(self):
        self.rules["commercial_open_core"]["core_machine_contracts"] = [
            "schemas/runtime/runtime-session.schema.json"
        ]
        self.assertTrue(any("审查范围不得移除" in x for x in self.issues()))

    def test_future_runtime_package_manifest_is_also_checked(self):
        # The formal runtime-package schema is currently in a Draft PR.
        # When it lands, checkout/activation secrets must be rejected there too.
        path = self.root / "schemas/runtime/runtime-package-manifest.schema.json"
        path.write_text(json.dumps({
            "properties": {
                "packageId": {"type": "string"},
                "entitlementToken": {"type": "string"},
            }
        }), encoding="utf-8")
        self.assertTrue(any("entitlementToken" in x for x in self.issues()))

    def test_component_entitlement_requirements_are_not_a_payment_secret(self):
        path = self.root / "schemas/runtime/runtime-package-manifest.schema.json"
        path.write_text(json.dumps({
            "properties": {
                "marketplaceSource": {"type": "string"},
                "entitlementRequirements": {"type": "array"},
                "componentProductId": {"type": "string"},
            }
        }), encoding="utf-8")
        self.assertEqual([], self.issues())

    def test_market_payment_and_entitlement_token_are_rejected(self):
        path = self.root / "schemas/runtime/runtime-package-manifest.schema.json"
        path.write_text(json.dumps({
            "properties": {
                "marketplacePaymentToken": {"type": "string"},
                "entitlementToken": {"type": "string"},
            }
        }), encoding="utf-8")
        err = self.issues()
        self.assertTrue(any("marketplacePaymentToken" in e and "entitlementToken" in e for e in err))

    def test_missing_runtime_contract_is_error(self):
        self.runtime_schema.unlink()
        self.assertTrue(any("契约缺失" in x for x in self.issues()))


if __name__ == "__main__":
    unittest.main()
