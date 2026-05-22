# ProtocolAdapter / RuntimeDataBridge 最小数据入口方案

> 目标版本：V0.1.0.0  
> 状态：技术方案确认  
> 关联架构：RuntimeDataBridge ← ProtocolAdapter ← 外部协议数据源

---

## 1. 当前架构回顾

```
外部数据源 (JSON 文件)
     ↓
TagServiceFactory → StaticTagService / MockTagService (ITagService 实现)
                          ↓
RuntimeDataBridge (持有 ITagService*，维护 m_tagCache，提供 sourcePath 解析)
     ↓
BindingEngine → QML UI Property
ActionExecutor → RuntimeDataBridge → ITagService (writeTag 回写)
FlowRuntime (编排上述三者)
```

关键特性：
- **RuntimeDataBridge 不依赖具体 ITagService 实现**，通过抽象接口交互
- 构造时接收 `ITagService*`，使用的方法集：`hasTag()`、`getTagValue()`、`getTagInfo()`、`getAllTags()`、`updateTagValue()`
- 信号：`tagValueChanged`、`tagAdded`、`tagRemoved`

## 2. ProtocolAdapter 插入位置

**推荐方案：ProtocolAdapter 作为 ITagService 的新实现类。**

```
外部协议 (Modbus / OPC UA / MQTT / Simulator)
     ↓
ProtocolAdapter (实现 ITagService 接口)
     ↓  (ITagService*)
RuntimeDataBridge (零修改)
     ↓
BindingEngine / ActionExecutor / FlowRuntime (零修改)
```

### 方案优势

| 评估维度 | 评分 | 说明 |
|---------|:---:|------|
| 代码侵入 | ★★★★★ | 零侵入，无需修改现有 RuntimeDataBridge |
| 职责清晰 | ★★★★★ | ProtocolAdapter 只负责协议到 ITagService 的映射 |
| 可测试性 | ★★★★★ | MockTagService 可模拟协议行为 |
| 渐进式扩展 | ★★★★★ | 可逐步添加 Modbus/MQTT/OPC UA 实现 |
| 风险 | 低 | 不影响现有 DataFlow 数据流 |

### 其他方案及其不采纳原因

| 方案 | 不采纳原因 |
|------|-----------|
| 在 RuntimeDataBridge 内部嵌入协议逻辑 | 违反单一职责，破坏 RuntimeDataBridge 抽象层 |
| ProtocolAdapter 作为独立服务与 RuntimeDataBridge 并列 | 增加 RuntimeDataBridge 初始化耦合，需新增 `addAdapter` 方法 |
| QML 直连协议 | 违反模型驱动原则，不允许 |

## 3. ProtocolAdapter 最小接口

### 3.1 核心接口 = ITagService

ProtocolAdapter 只需实现 `ITagService` 接口（已在 `shared/core/services/itagservice.h` 中定义）：

```cpp
class ITagService : public QObject {
    Q_OBJECT
public:
    virtual bool hasTag(const QString &name) const = 0;
    virtual QVariant getTagValue(const QString &name) const = 0;
    virtual QVariantMap getTagInfo(const QString &name) const = 0;
    virtual QStringList getAllTags() const = 0;
    virtual bool updateTagValue(const QString &name, const QVariant &value) = 0;
    // ... signals: tagValueChanged, tagAdded, tagRemoved
};
```

### 3.2 协议生命周期扩展

除 ITagService 接口外，ProtocolAdapter 需额外管理：

```cpp
class ProtocolAdapter : public ITagService {
    Q_OBJECT
public:
    // ── 生命周期 ──
    virtual bool connectToSource(const QVariantMap &config) = 0;  // 连接协议源
    virtual void disconnectFromSource() = 0;                        // 断开连接
    virtual bool isConnected() const = 0;                          // 连接状态
    virtual QString adapterType() const = 0;                       // 协议类型标识

    // ── 数据同步 ──
    virtual void startPolling(int intervalMs = 1000) = 0;          // 启动轮询
    virtual void stopPolling() = 0;                                 // 停止轮询
    virtual void requestRefresh(const QString &tagName = "") = 0;   // 请求单 tag 刷新

signals:
    void connected();                       // 协议连接成功
    void disconnected();                    // 协议断开
    void connectionError(const QString &message);  // 连接错误
};
```

### 3.3 最小实现示例（SimulatorAdapter）

```cpp
class SimulatorAdapter : public ProtocolAdapter {
    // 核心行为：
    // - 内部定时器模拟数据变化
    // - 注册一组 tag，定时+0.5~+2.0 随机值
    // - emit tagValueChanged 触发 BindingEngine 刷新
    // - 实现所有 ITagService 虚函数
};
```

## 4. RuntimeDataBridge 的扩展可能性

虽然 RuntimeDataBridge 对 ProtocolAdapter 零修改，但 V0.2.0.0+ 可考虑以下扩展：

| 扩展点 | 范围 | 用途 |
|--------|------|------|
| `sourceQuality(name)` | V0.2.0.0+ | 返回数据质量（good/bad/uncertain） |
| `sourceTimestamp(name)` | V0.2.0.0+ | 返回数据时间戳 |
| `setAdapter(name, adapter)` | V0.2.0.0+ | 多数据源切换（Static → Protocol） |

### V0.1.0.0 不做：

- 多数据源合并
- 数据质量标记
- 断线重连 UI 反馈
- 协议配置持久化（由 Designer 负责）

## 5. 方案可行性验证

### 5.1 编译验证

```cmake
# 新建文件 shared/core/services/protocoladapter.h
class ProtocolAdapter : public ITagService {
    // 上述接口
};
```

ProtocolAdapter 从 `ITagService` 继承，`RuntimeDataBridge` 构造时接收 `ITagService*`，因此：

```cpp
ProtocolAdapter *adapter = new SimulatorAdapter(config);
RuntimeDataBridge bridge(adapter);  // ✅ 编译通过，无需修改 RuntimeDataBridge
```

### 5.2 运行时数据流

```
ProtocolAdapter (定时轮询/事件驱动)
  ↓ emit tagValueChanged(name, newValue)
RuntimeDataBridge.handleTagValueChanged(name, newValue)
  ↓ 更新 m_tagCache
  ↓ emit tagValueChanged(name, newValue)
BindingEngine.refreshBinding(name)
  ↓ 更新绑定中所有关联控件属性
QML UI Property
```

### 5.3 与 StaticTagService 的差异

| 维度 | StaticTagService | ProtocolAdapter |
|------|:---:|:---:|
| 数据来源 | JSON 文件 | 外部协议 |
| 数据更新 | 手动 `updateTagValue` | 定时轮询/事件推送 |
| tag 数量 | 固定 | 动态（协议发现） |
| 连接管理 | 无 | connect/disconnect |
| 适用场景 | 开发/演示 | 真实数据对接 |

## 6. 实施路线

### Phase 1（V0.1.0.0 内完成）
1. 定义 `ProtocolAdapter` 抽象接口类（继承 ITagService）
2. 实现 `SimulatorAdapter`（模拟数据变化，用于验证）
3. 在 `RuntimeDataBridge` 测试中验证 `SimulatorAdapter` 可替换 `StaticTagService`
4. 文档确认（本文档）

### Phase 2（V0.2.0.0+）
1. 实现 `ModbusAdapter`（基于 libmodbus）
2. 实现 `MQTTAdapter`（基于 Qt MQTT 或 paho）
3. Designer 协议配置 UI
4. 连接状态监控

## 7. 验收标准

- [x] 方案文档经架构审查通过
- [ ] ProtocolAdapter 接口定义已提交
- [ ] SimulatorAdapter 可运行验证
- [ ] RuntimeDataBridge 在 SimulatorAdapter 下正常工作
- [ ] 单元测试覆盖 SimulatorAdapter 数据变化流程
- [ ] CI build success

## 8. 文件变更清单（Phase 1）

| 文件 | 变更类型 | 说明 |
|------|---------|------|
| `shared/core/services/protocoladapter.h` | **新增** | ProtocolAdapter 抽象接口 |
| `shared/core/services/impl/simulatoradapter.h` | **新增** | SimulatorAdapter 声明 |
| `shared/core/services/impl/simulatoradapter.cpp` | **新增** | SimulatorAdapter 实现 |
| `docs/archive/developer/protocol-adapter-minimal-entry-plan.md` | **新增** | **本文档** |
