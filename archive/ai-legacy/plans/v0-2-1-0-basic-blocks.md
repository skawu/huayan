# V0.2.1.0 基础块库实施计划

## TL;DR

> **交付物**: AI/AO/DI/DO/PID 块库 FBTypeRegistry 注册 + RustFS 接口验证
> **代码改动**: ~5 个文件，纯新增，无重构
> **前置依赖**: V0.2.0.0 ✅ 23/23
> **预计耗时**: ~30 分钟

---

## Scope

### In Scope

| # | 做什么 | 验收标准 |
|---|--------|----------|
| T1 | 创建 `BlockRegistryInit.cpp`，将 AI/AO/DI/DO/PID 注册到 `FBTypeRegistry` | `FBTypeRegistry::availableTypes()` 返回 5 个块名 |
| T2 | 更新 `Serializer.cpp`：优先通过 `FBTypeRegistry` 创建块，降级到旧 if-else 链 | 序列化往返测试仍通过 |
| T3 | **RustFS 验证**：确认 `RustFSClient` + `LocalFileSystemRustFS` 可独立编译，测试通过 | `ctest -R rustfs` 通过 |
| T4 | 创建 `docs/02-roadmap/v0.2.1.0-release-gate.md` 发布门禁文档 | 包含完成的解释 + RustFS 范围说明 |
| T5 | 全量验证：编译通过 + 44 个块测试通过 + 编码检查 | `cmake --build` ✅、`ctest` 34/34 ✅、编码检查 ✅ |

### Out of Scope

- Runtime IEC61499 集成（块执行引擎、定时调度、IO 绑定）→ **V0.3.x**
- QML 块配置 UI → **V0.3.x Designer**
- Block 到 Block 的数据连接（FBNetwork 执行）→ **V0.3.x**
- 块与 RustFS 的集成（RustFS 持久化块配置）→ **V0.2.2+**
- FBTypeDefinition 类型定义导出（JSON schema）→ **V0.3.x**

---

## 依赖图

```
T1 (Registry 注册) ─→ T2 (Serializer 整合) ─→ T5 (全量验证)
                                                     ↑
T3 (RustFS 验证) ─────────────────────────────────┘
                                                     ↑
T4 (发布门禁文档) ──────────────────────────────┘
```

T1/T3/T4 可并行执行 → T2 依赖 T1 → T5 依赖 T1/T2/T3/T4

---

## 详细任务

### T1: FBTypeRegistry 注册（~10 分钟）

**做什么**:
在 `src/iec61499/blocks/` 下创建 `BlockRegistryInit.cpp`，内容为：
```cpp
#include "FBTypeRegistry.h"
#include "AIBlock.h"
#include "AOBlock.h"
#include "DIBlock.h"
#include "DOBlock.h"
#include "PIDBlock.h"

namespace {

bool registrations = []() {
    auto &reg = FBTypeRegistry::instance();
    reg.registerType("AIBlock",  []() { return new AIBlock(); });
    reg.registerType("AOBlock",  []() { return new AOBlock(); });
    reg.registerType("DIBlock",  []() { return new DIBlock(); });
    reg.registerType("DOBlock",  []() { return new DOBlock(); });
    reg.registerType("PIDBlock", []() { return new PIDBlock(); });
    return true;
}();

} // anonymous namespace
```

或者直接在 FBTypeRegistry.cpp 中注册（但建议分文件，保持 SRP）。

**必须做**:
- 用 `FBTypeRegistry::registerType(QString, FactoryFunc)` API
- 用模块静态初始化保证在 `Serializer` 使用前完成注册
- 添加到 `src/iec61499/CMakeLists.txt` 的源文件列表

**禁止做**:
- 不修改现有的 5 个块类
- 不改动 `FBTypeRegistry` 接口
- 不引入新依赖

**验收标准**:
- `grep "registerType" src/iec61499/blocks/BlockRegistryInit.cpp` → 5 行
- `grep "BlockRegistryInit" src/iec61499/CMakeLists.txt` → 源文件已添加
- 编译通过，`FBTypeRegistry::instance().availableTypes()` 返回 `["AIBlock","AOBlock","DIBlock","DOBlock","PIDBlock"]`
- 验证方式：写一个极简测试或手动在 `test_basic_blocks.cpp` 添加 `QCOMPARE` 断言

---

### T2: Serializer 整合 FBTypeRegistry（~5 分钟）

**做什么**:
修改 `Serializer.cpp` 第 160-174 行（BASIC 类型创建的 if-else 链）：
```cpp
case FBType::BASIC: {
    const QString blockType = json.value(QStringLiteral("blockType")).toString();
    // 优先通过 FBTypeRegistry 创建
    fb = FBTypeRegistry::instance().create(blockType, parent);
    if (!fb) {
        // 降级到旧硬编码链
        if (blockType == QLatin1StringView(AIBlock::BLOCK_TYPE)) {
            fb = new AIBlock(parent);
        } else if (blockType == QLatin1StringView(AOBlock::BLOCK_TYPE)) {
            fb = new AOBlock(parent);
        // ... 其余块
        } else {
            fb = new BasicFunctionBlock(parent);
        }
    }
    break;
}
```

**必须做**:
- Include `FBTypeRegistry.h`（如尚未包含）
- 如果在 Registry 创建成功，跳过旧链
- `Serializer::registerBlockTypes()` 调用确保 BlockRegistryInit 先触发

**禁止做**:
- 不删除旧 if-else 链（Registry 可能未初始化）
- 不改变序列化格式

**验收标准**:
- `test_basic_blocks.cpp` 中的 `serializationRoundTrip()` 测试全部通过
- 所有 5 个块类型的 JSON 反序列化正常

---

### T3: RustFS 验证（~5 分钟）

**做什么**:
确认 `src/rustfs/` 状态：

**必须做**:
- `ls src/rustfs/*.{h,cpp}` → 接口 + 实现存在
- `grep -r "RustFS" CMakeLists.txt` → 已编译
- `ctest -R rustfs` → 测试通过
- 将测试结果记录到 `.omo/evidence/` 中

**禁止做**:
- 不改动 RustFS 代码

**验收标准**:
- 所有测试通过
- 证据文件记录结果

---

### T4: 发布门禁文档（~5 分钟）

**做什么**:
创建 `docs/02-roadmap/v0.2.1.0-release-gate.md`，参考 V0.2.0.0 格式。

**必须做**:
- 标题：`V0.2.1.0 基础块库 — Release Gate`
- 门禁清单：
  1. AI/AO/DI/DO/PID 块源代码 ✅（V0.2.0.0 阶段完成）
  2. 44 个测试用例通过 ✅
  3. FBTypeRegistry 注册 ✅（引用 T1）
  4. Serializer Registry 整合 ✅（引用 T2）
  5. RustFS 接口 ✅（引用 T3）
  6. ctest 全部通过 ✅
  7. 编码检查通过 ✅
- 备注：RustFS 仅包含接口 + 本地实现，RustFS 与块库集成为 V0.2.2+

**禁止做**:
- 不改变 V0.2.0.0 门禁文档

**验收标准**:
- 文件存在，格式一致，内容与实施状态匹配

---

### T5: 全量验证（~5 分钟）

**做什么**:
1. `cmake --build build` → 编译通过
2. `cd build && ctest --output-on-failure` → 全部通过
3. `python tools/ai-governance/check_text_encoding.py` → 编码检查通过
4. `lsp_diagnostics` 扫描改动文件无错误

**必须做**:
- 验证后创建 `.omo/evidence/v0.2.1.0-validation.md`
- T1-T4 中未在代码层验证的条目在此确认

**验收标准**:
- 构建 PASS，测试 34/34（或更多）通过，编码检查 PASS

---

## 执行顺序

```
Phase 1 ── T1 + T3 + T4（并行）
               ↓
Phase 2 ── T2（依赖 T1）
               ↓
Phase 3 ── T5（依赖全部）
```

## 成功标准

- [ ] `git tag v0.2.1.0` 可打 tag
- [ ] `FBTypeRegistry::availableTypes()` 返回 5 个块
- [ ] 44 个块测试 + 所有测试通过
- [ ] RustFS 编译 + 测试通过
- [ ] 发布门禁文档完整
