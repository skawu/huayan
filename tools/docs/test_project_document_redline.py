#!/usr/bin/env python3

import json
import tempfile
import unittest
from pathlib import Path

import validate_docs


class ProjectDocumentRedlineTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        (self.root / "schemas").mkdir(parents=True)
        (self.root / "docs" / "zh-CN").mkdir(parents=True)
        self.rules = {
            "locales": {"zh-CN": {}},
            "project_document_redline": {
                "schema_path": "schemas/project-document.schema.json",
                "forbidden_schema_keys": ["examples"],
                "formal_doc_suffixes": [".md", ".json", ".yaml", ".yml"],
                "instance_signatures": [
                    ["metadata", "model"],
                    ["schemaVersion", "projectId"],
                ],
                "forbidden_path_names": ["fixture", "fixtures"],
            },
        }
        self.write_schema({"type": "object", "properties": {"metadata": {"type": "object"}}})

    def tearDown(self) -> None:
        self.temp.cleanup()

    def write_schema(self, value: dict) -> None:
        (self.root / "schemas" / "project-document.schema.json").write_text(
            json.dumps(value), encoding="utf-8"
        )

    def validate(self) -> list[str]:
        errors: list[str] = []
        validate_docs.validate_project_document_redline(self.root, self.rules, errors)
        return errors

    def test_schema_examples_are_rejected_recursively(self) -> None:
        self.write_schema({"type": "object", "properties": {"model": {"examples": [{}]}}})
        self.assertTrue(any("示例键" in error for error in self.validate()))

    def test_serialized_instance_in_markdown_fence_is_rejected(self) -> None:
        path = self.root / "docs" / "zh-CN" / "contract.md"
        path.write_text(
            "# Contract\n\n```json\n{\"metadata\": {}, \"model\": {}}\n```\n",
            encoding="utf-8",
        )
        self.assertTrue(any("完整或局部实例" in error for error in self.validate()))

    def test_schema_format_fragment_is_not_misclassified_as_instance(self) -> None:
        path = self.root / "docs" / "zh-CN" / "contract.md"
        path.write_text(
            "# Contract\n\n```json\n{\"type\": \"object\", \"properties\": {\"metadata\": {}, \"model\": {}}}\n```\n",
            encoding="utf-8",
        )
        self.assertEqual([], self.validate())

    def test_field_names_in_prose_are_allowed(self) -> None:
        path = self.root / "docs" / "zh-CN" / "contract.md"
        path.write_text("# Contract\n\nmetadata 与 model 是格式字段。\n", encoding="utf-8")
        self.assertEqual([], self.validate())

    def test_fixture_directory_under_formal_docs_is_rejected(self) -> None:
        folder = self.root / "docs" / "zh-CN" / "fixtures"
        folder.mkdir()
        (folder / "payload.json").write_text("{}", encoding="utf-8")
        self.assertTrue(any("测试夹具" in error for error in self.validate()))


if __name__ == "__main__":
    unittest.main()
