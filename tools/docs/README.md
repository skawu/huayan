# Huayan 文档治理工具

本目录提供 V7.1 文档体系的离线可执行门禁。

```bash
python -m unittest discover -s tools/docs -p "test_*.py"
python tools/docs/inventory.py
python tools/docs/render_control_header.py --check
python tools/docs/check_product_identity.py
python tools/docs/validate_docs.py
python tools/docs/validate_docs.py --changed-base origin/main
python tools/docs/validate_docs.py --strict-legacy
```

- `inventory.py` 无后缀遗漏地扫描 `docs/` 全部中央文档资产，并补充仓库和组件级文档入口，生成文档资产台账 CSV。
- `validate_docs.py` 检查四语言目录白名单、本地化状态、统一文档外壳、治理所有者控制、元数据、严格遗留路径及已下线路径回流，并调用产品身份防漂移检查。
- `check_product_identity.py` 只拦截现行入口中明确错误的上位产品冠名和定义；真实 SCADA/HMI 行业场景及 `HuayanSCADA`/`SCADARuntime` 兼容 token 不在自动替换范围。对应 `test_product_identity.py` 覆盖错误定位与合法场景反例。
- 稳定模式同时使用 `--changed-base` 与 `--strict-legacy`：基线无法解析时失败关闭，遗留路径、禁止片段和已下线路径必须持续清零。
- `rules.json` 是目录、状态和基础元数据规则的机器可读来源。

脚本只使用 Python 标准库，不得默认联网安装依赖。
