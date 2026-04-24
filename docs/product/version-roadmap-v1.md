# 华颜 V1 版本路线图

## 1. 当前版本定位
- 当前目标版本：`V1.0.0.0`
- 版本类型：开源工业 SCADA 第一版
- 功能边界基线：`docs/product/v1-feature-list.md`

## 2. V1.0.0.0 路线
### 2.1 版本目标
1. 建立 Designer → ProjectDocument → Runtime 的可用主链。
2. 交付三张核心 P0 页面的可运行基线。
3. 交付可复用样例、文档、构建与发布验证链。

### 2.2 必过能力包
1. 工程打开 / 保存 / Runtime 加载闭环。
2. RuntimeDataBridge 最小数据桥接链。
3. 正式 V1 样例工程可加载、可验证。
4. 顶层 `build/` 的 configure/build/install/pipeline/zip/编码检查全通过。

### 2.3 阻断项来源
阻断条件统一参照：
- `docs/product/v1-feature-list.md`
- `docs/release/release-gates-v1.md`

## 3. 后续版本占位
### V1.1（占位）
1. 闭环能力扩展（更多 binding/action 场景）
2. 运行态数据能力增强
3. 自动化回归覆盖扩展

### V1.2（占位）
1. 协议接入前置能力
2. 更完整测试体系
3. 工程能力扩展
