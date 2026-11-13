"""产品身份防漂移：误定位必须失败，真实 SCADA 场景必须放行。"""
import tempfile
import unittest
from pathlib import Path
from check_product_identity import check_product_identity, detect_identity_errors


class ProductIdentityTests(unittest.TestCase):
    def test_rejects_wrong_product_identity(self):
        for text in (
            'Huayan SCADA 项目交接',
            'Huayan HMI Designer',
            'Huayan 是 SCADA 平台',
            '华颜定位为传统SCADA系统',
            'Huayan is a SCADA platform',
            'OpenHuayan is an HMI tool',
            'Huayan（华颜）定位为传统SCADA系统',
            'Huayan项目是SCADA软件',
        ):
            with self.subTest(text=text):
                self.assertTrue(detect_identity_errors(text))

    def test_allows_valid_industry_scenarios_and_compat_tokens(self):
        for text in (
            'Huayan 是面向工业现场与工程交付的开源模型驱动工业应用平台。',
            'Huayan 不是传统 SCADA/HMI 产品。',
            'Huayan 支持 SCADA/HMI 场景，但平台不限于此。',
            '该水处理厂使用 PLC + SCADA。',
            'project(HuayanSCADA VERSION 0.8.2.1)',
            '"designerTarget": "SCADARuntime"',
        ):
            with self.subTest(text=text):
                self.assertFalse(detect_identity_errors(text))

    def test_current_roots_and_archives(self):
        with tempfile.TemporaryDirectory() as t:
            root = Path(t)
            canonical = root / 'docs/zh-CN/02-产品定义/Huayan产品定义.md'
            canonical.parent.mkdir(parents=True)
            canonical.write_text('Huayan 是模型驱动工业应用平台。', encoding='utf-8')
            old = root / 'archive/old.md'
            old.parent.mkdir()
            old.write_text('Huayan SCADA', encoding='utf-8')
            errors = []
            check_product_identity(root, errors)
            self.assertEqual([], errors)
            current = root / 'README.md'
            current.write_text('Huayan SCADA', encoding='utf-8')
            check_product_identity(root, errors)
            self.assertTrue(any('README.md' in e for e in errors))


if __name__ == '__main__':
    unittest.main()
