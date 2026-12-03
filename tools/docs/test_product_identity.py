"""产品身份防漂移：误定位必须失败，真实 SCADA 场景必须放行。"""
import tempfile
import unittest
from copy import deepcopy
from datetime import datetime, timezone
from pathlib import Path
from check_product_identity import check_product_identity, detect_identity_errors, check_handoff, IDENTITY, WORKFLOW, TOPICS, SOURCE_MARKERS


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
            'Control Center SCADA (Huayan Runtime)',
            'Modern industrial SCADA/HMI, product-grade, high-fidelity',
            'Huayan Designer 阶段目标：收敛为满足工业 SCADA 工程组态需求的产品',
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

    def test_handoff_requires_fresh_complete_sources(self):
        now = datetime(2026, 12, 3, 2, 0, tzinfo=timezone.utc)
        source = {'url': 'https://github.com/skawu/huayan/issues/2368#issuecomment-6817437882',
                  'revision': '6817437882', 'read_at': now.isoformat(), 'text_sha256': 'a' * 64}
        fresh = {topic: {'value': topic, 'sources': [deepcopy(source)]} for topic in TOPICS}
        for topic in TOPICS:
            fresh[topic]['sources'] = [dict(source, url='https://github.com/skawu/huayan/' +
                ('blob/main/' + marker.lstrip('/') if marker.endswith('.md') else
                 'issues/2368#issuecomment-' + marker if marker.isdigit() else marker.lstrip('/')))
                for marker in (SOURCE_MARKERS[topic] or ('/pull/3109',))]
        fresh['identity']['value'] = IDENTITY + '\n' + WORKFLOW
        errors = []
        check_handoff(deepcopy(fresh), fresh, errors, now)
        self.assertEqual([], errors)
        for kind in ('missing_topic', 'missing_source', 'stale_time', 'stale_revision', 'old_title', 'narrow_goal', 'conflict', 'unreadable'):
            with self.subTest(kind=kind):
                claim, actual = deepcopy(fresh), deepcopy(fresh)
                if kind == 'missing_topic': del claim['decisions']
                if kind == 'missing_source': actual['stage']['sources'] = []
                if kind == 'stale_time': actual['rules']['sources'][0]['read_at'] = '2026-04-29T00:00:00+00:00'
                if kind == 'stale_revision': claim['execution']['sources'][0]['revision'] = 'obsolete'
                if kind == 'old_title': actual['identity']['value'] = 'Huayan SCADA 项目负责人'
                if kind == 'narrow_goal': actual['goal']['value'] = '满足工业 SCADA 工程组态需求的产品'
                if kind == 'conflict': claim['goal']['value'] = '过期阶段目标'
                if kind == 'unreadable': actual['rules']['sources'][0]['text_sha256'] = ''
                if kind in ('missing_source', 'stale_time', 'old_title', 'narrow_goal', 'unreadable'):
                    claim = deepcopy(actual)
                errors = []
                check_handoff(claim, actual, errors, now)
                self.assertTrue(errors)


if __name__ == '__main__':
    unittest.main()

