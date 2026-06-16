# Huayan Project Structure V0.3

状态：canonical-draft  
更新时间：2026-06-16

## 1. 结论

当前根目录确实偏多，且部分目录语义重复。

V0.3 不应继续增加根目录。下一阶段应执行根目录收敛，把仓库从“按历史功能堆目录”调整为“按产品平台分层组织”。

## 2. 当前根目录问题

### 2.1 一级目录过多

当前根目录已经同时承载：

- 平台内核
- Qt 应用
- 服务入口
- 协议网关
- 第三方依赖
- 测试
- 文档
- 示例
- 构建脚本
- 历史源码

这会导致新开发者无法判断：

- 哪些是主线代码
- 哪些是历史兼容
- 哪些是平台内核
- 哪些是应用入口
- 哪些是独立服务

### 2.2 `src/` 与新架构冲突

当前已有 `core/`、`designer/`、`runtime/`、`services/`、`gateways/`，此时根目录继续保留大而泛的 `src/` 会造成歧义。

建议：

- `src/iec61499` 迁入 `extensions/iec61499` 或 `modules/iec61499`
- `src/rustfs` 迁入 `integrations/rustfs`
- `src/i18n` 迁入 `apps/common/i18n` 或 `shared/i18n`

### 2.3 `designer/` 和 `runtime/` 应归入 apps

`designer/` 与 `runtime/` 都是应用入口，不应长期作为一级目录和 `core/`、`services/` 平级。

建议迁移为：

```text
apps/
├─ designer/
└─ runtime/
```

目标可执行仍保持：

```text
HuayanDesigner
HuayanRuntime
```

### 2.4 `gateways/` 和 `services/` 边界需要保留但收口

`gateways/` 是协议接入框架库；`services/` 是可部署服务入口。

这两个目录可以保留为一级目录，但必须严格保持：

```text
gateways/   = library/framework
services/   = deployable process entry
```

### 2.5 `shared/` 应限制范围

`shared/` 容易变成垃圾桶目录。

建议只保留：

- UI 共享 QML
- 临时兼容代码
- 迁移期遗留代码

新平台内核不得再进入 `shared/`。

## 3. 推荐根目录目标结构

V0.3 建议将根目录收敛为：

```text
apps/              # HuayanDesigner / HuayanRuntime 等应用入口
core/              # 标准 C++ 平台内核
services/          # hy-* 可部署服务入口
gateways/          # 协议接入框架与 adapter 库
extensions/        # IEC61499 等可选扩展能力
integrations/      # RustFS、TDengine、PostgreSQL 等外部系统集成
docs/              # 文档
examples/          # 示例工程
cmake/             # CMake 公共模块
scripts/           # 构建、部署、维护脚本
tests/             # 测试
third_party/       # 第三方源码或 vendored dependency
```

不建议继续保留为一级目录：

```text
src/       # 过于泛化，应拆入 extensions / integrations / shared
shared/    # 长期应弱化，不能承载新主线能力
```

## 4. 最小迁移路线

### Phase 1：先加规则，不移动代码

- 冻结新增根目录。
- 新代码只能进入目标结构。
- `src/` 不再新增平台主线能力。
- `shared/` 不再新增平台内核能力。

### Phase 2：迁移 Qt 应用目录

```text
designer/ -> apps/designer/
runtime/  -> apps/runtime/
```

迁移后目标名仍为：

```text
HuayanDesigner
HuayanRuntime
```

### Phase 3：拆分 src

```text
src/iec61499 -> extensions/iec61499
src/rustfs   -> integrations/rustfs
src/i18n     -> shared/i18n 或 apps/common/i18n
```

### Phase 4：清理 shared

- `shared/qml` 可保留或迁入 `apps/common/qml`
- `shared/core/services` 只作为迁移参考，不再新增功能

## 5. 当前保留与收敛建议

| 当前目录 | 是否保留一级目录 | 建议 |
|---|---:|---|
| `core/` | 是 | 平台内核主线 |
| `gateways/` | 是 | 协议框架库 |
| `services/` | 是 | 可部署服务入口 |
| `designer/` | 否 | 迁入 `apps/designer/` |
| `runtime/` | 否 | 迁入 `apps/runtime/` |
| `src/` | 否 | 拆入 `extensions/`、`integrations/`、`shared/` |
| `shared/` | 暂时保留 | 迁移期兼容，后续弱化 |
| `docs/` | 是 | 保留 |
| `examples/` | 是 | 保留 |
| `tests/` | 是 | 保留 |
| `cmake/` | 是 | 保留 |
| `scripts/` | 是 | 保留 |
| `third_party/` | 是 | 保留，但需许可证审查 |

## 6. 根目录新增规则

从 V0.3 开始，除 Owner Gate 外，禁止新增一级目录。

允许新增的一级目录仅限：

```text
apps/
extensions/
integrations/
```

并且只能用于迁移收敛，不用于随意扩展。

## 7. 依赖方向

```text
apps/        -> core / services client / shared UI
authoring UI -> project model engine
runtime UI   -> runtime bridge -> core
services/    -> core + gateways
gateways/    -> core
extensions/  -> core
integrations/-> core or services
core/        -> no Qt, no gateways, no services
```

禁止：

```text
core -> apps
core -> services
core -> gateways
gateways -> services
services -> apps
```

## 8. 结论

根目录确实应该收敛。

当前不建议马上大规模移动，因为会影响 CMake、测试、安装、资源路径和文档引用。

建议先执行：

1. 冻结新增一级目录。
2. 新增 `apps/`，迁移 `designer/`、`runtime/`。
3. 新增 `extensions/`、`integrations/`，逐步拆 `src/`。
4. 逐步弱化 `shared/`。

这比继续在根目录堆 `designer/ runtime/ src/ core/ services/ gateways/` 更清晰。