# Huayan 文档治理工具

本目录提供 V7.1 文档体系的离线可执行门禁。

```bash
python -m unittest discover -s tools/docs -p "test_*.py"
python tools/docs/inventory.py
python tools/docs/render_control_header.py --check
python tools/docs/validate_docs.py
python tools/docs/validate_docs.py --changed-base origin/main
python tools/docs/validate_docs.py --strict-legacy
```

- `inventory.py` 无后缀遗漏地扫描 `docs/` 全部中央文档资产，并补充仓库和组件级文档入口，生成迁移台账 CSV。
- `validate_docs.py` 检查四语言目录白名单、本地化状态、统一文档外壳、治理所有者控制、元数据及旧目录新增/重命名/复制。
- 迁移阶段使用 `--changed-base` 阻断新的遗留内容；基线无法解析时必须失败关闭，阶段 F 再启用 `--strict-legacy` 要求旧路径清零。
- `rules.json` 是目录、状态和基础元数据规则的机器可读来源。

脚本只使用 Python 标准库，不得默认联网安装依赖。
