# Phase 2.5 Backend — B.1b, B.3, B.5: ProtocolAdapterRegistry + DataSourceManager + --datasource CLI

## TL;DR

> **Quick Summary**: Implement the remaining Phase 2.5 backend components — ProtocolAdapterRegistry (.cpp implementation), DataSourceManager (new orchestrator class), and `--datasource` CLI headless mode for SCADARuntime.
>
> **Deliverables**:
> - `shared/core/services/iprotocoladapter.cpp` — ProtocolAdapterRegistry 静态工厂实现
> - `shared/core/services/impl/modbusadapter.cpp` — ModbusAdapter 自动注册 static initializer
> - `shared/core/services/datasourcemanager.h/.cpp` — DataSourceManager 新类
> - `tests/unit/test_datasourcemanager.cpp` — DataSourceManager 单元测试
> - `runtime/src/main.cpp` — 增加 `--datasource` CLI 无头模式分支
> - `shared/CMakeLists.txt` / `tests/unit/CMakeLists.txt` — CMake 更新
>
> **Estimated Effort**: Quick (1-2 hours)
> **Parallel Execution**: YES — 3 waves, max 2 concurrent
> **Critical Path**: Task 1 → Task 3 → Task 4 → Task 5

---

## Context

### Original Request
Phase 2.5 后台开发：B.1b ProtocolAdapterRegistry、B.3 DataSourceManager、B.5 `--datasource` CLI。

### Already Built (no changes needed)
- **B.1 IProtocolAdapter**: 完整接口已定义于 `shared/core/services/iprotocoladapter.h` — Q_INVOKABLE 生命周期(connect/disconnect/isConnected)、数据操作(readTag/writeTag)、信号(connected/disconnected/tagValueReceived/tagQualityReceived/tagValueWritten)、配置(configure)、类型标识(adapterType)
- **B.2 DataSourceNode**: 完整实现于 `shared/core/project/datasourcenode.h/.cpp` — toJson/fromJson/listToJson/listFromJson/isValidType/supportedTypes，测试已存在
- **B.4 ModbusAdapter**: 完整实现于 `shared/core/services/impl/modbusadapter.h/.cpp` — 基于 libmodbus，poll 轮询、readTag/writeTag、setTestSocket(socketpair 测试支持)，测试已存在
- **RuntimeDataBridge::connectProtocolQuality(QObject*)**: 已存在，用于连接协议适配器质量信号
- **ProjectModel::dataSources**: 已序列化 QList<DataSourceNode>，.hy 文件可加载

### Design Decisions
- **Registry**: 静态 QMap<QString, ProtocolAdapterFactory> + QMutex 保护，写在新建 `iprotocoladapter.cpp` 中（与接口头文件同名，添加 CMakeLists.txt）
- **Modbus 自动注册**: 在 `modbusadapter.cpp` 中添加 static initializer，调用 `ProtocolAdapterRegistry::registerAdapter("modbusTcp", ...)` 和 `registerAdapter("modbusRtu", ...)`。两个 key 用相同工厂，transport 通过 configure() 区分
- **DataSourceManager**: QObject 子类，内部 `AdapterEntry { DataSourceNode, IProtocolAdapter* }`，接收节点列表 → Registry 创建适配器 → 管理 connect/disconnect/startPolling/stopPolling → 调用 `RuntimeDataBridge::connectProtocolQuality()`
- **--datasource CLI**: 在 `main()` 最顶端（`QGuiApplication` 之前）检测 `--datasource` 参数，分支到 `QCoreApplication` 无头模式：加载 .hy 项目 → 创建 DataSourceManager → 启动适配器 → stdout 输出 tag 值 → SIGINT 优雅停止
- **子 agent 不可用**: 所有文件编辑 + bash 编译验证直接在本会话中完成，无 `task()` 代理分发

### CodeGraph Context
- ProtocolAdapterRegistry 声明: `shared/core/services/iprotocoladapter.h:214`
- IProtocolAdapter 接口: `shared/core/services/iprotocoladapter.h:30`
- RuntimeDataBridge: `shared/core/services/runtimedatabridge.h/.cpp`
- ModbusAdapter connect: `shared/core/services/impl/modbusadapter.cpp:80`
- DataSourceNode: `shared/core/project/datasourcenode.h/.cpp`
- main.cpp 入口: `runtime/src/main.cpp:46`
- 测试模式: `tests/unit/test_statictagservice.cpp` — huayan_add_unit_test 宏

---

## Work Objectives

### Core Objective
完成 Phase 2.5 后台三个组件，使 Runtime 能通过 DataSourceNode 配置在无头模式下启动协议适配器并进行数据轮询。

### Concrete Deliverables
- `shared/core/services/iprotocoladapter.cpp` (新建)
- `shared/core/services/datasourcemanager.h` (新建)
- `shared/core/services/datasourcemanager.cpp` (新建)
- `tests/unit/test_datasourcemanager.cpp` (新建)
- `shared/core/services/impl/modbusadapter.cpp` (修改：添加 static initializer)
- `runtime/src/main.cpp` (修改：添加 --datasource CLI)
- `shared/CMakeLists.txt` (修改：添加新源文件)
- `tests/unit/CMakeLists.txt` (修改：添加新测试)

### Definition of Done
- [ ] `cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build` 通过
- [ ] `cd build && ctest --output-on-failure --test-dir tests/unit` 全部通过（含 test_datasourcemanager）
- [ ] `cd build && runtime/SCADARuntime --datasource --project path/to/test.hy` 启动并输出 tag 值
- [ ] `SIGINT` 发送后 SCADARuntime 优雅退出（exit code 0），无 QML 模块加载

### Must Have
1. ProtocolAdapterRegistry 静态工厂可注册/创建适配器，线程安全
2. ModbusAdapter 在库加载时自动注册到 Registry（"modbusTcp", "modbusRtu"）
3. DataSourceManager 从 DataSourceNode 列表创建和管理适配器生命周期
4. `--datasource` CLI 模式在无 QML 环境下启动适配器并 stdout 输出数据
5. 通过 ctest 全部测试

### Must NOT Have (Guardrails)
1. 不得修改 IProtocolAdapter 接口定义
2. 不得修改 DataSourceNode 数据结构
3. 不得修改 RuntimeDataBridge 核心逻辑
4. 不得引入新的第三方依赖
5. 不得在 --datasource 模式下加载 QML 模块或创建 QGuiApplication

---

## Verification Strategy (MANDATORY)

> **ZERO HUMAN INTERVENTION** — ALL verification is agent-executed. No exceptions.

### Test Decision
- **Infrastructure exists**: YES (CMake + CTest + Qt6::Test)
- **Automated tests**: TDD for DataSourceManager, none for Registry (thin wrapper), CLI tested by bash
- **Framework**: Qt6::Test via huayan_add_unit_test macro

### QA Policy
- 每个 task 包含 agent 可执行的 QA 场景
- 证据保存至 `.omo/evidence/task-{N}-{scenario}.{ext}`

---

## Execution Strategy

### Parallel Execution Waves

```
Wave 1 (Foundation — 1 task):
└── Task 1: ProtocolAdapterRegistry .cpp + CMake update

Wave 2 (Core — 2 parallel tasks, depends: 1):
├── Task 2: ModbusAdapter auto-registration static init
└── Task 3: DataSourceManager new class h/cpp

Wave 3 (Integration — 2 parallel tasks, depends: 3):
├── Task 4: DataSourceManager unit test
└── Task 5: --datasource CLI mode in main.cpp

Wave FINAL (Verification):
├── F1: Plan compliance audit (oracle)
├── F2: Code quality review (unspecified-high)
├── F3: Real manual QA (unspecified-high)
└── F4: Scope fidelity check (deep)
```

### Dependency Matrix
- **1**: no deps → blocks 2, 3
- **2**: depends 1 → blocks nothing
- **3**: depends 1 → blocks 4, 5
- **4**: depends 3 → blocks nothing
- **5**: depends 3 → blocks nothing
- **F1-F4**: depends all → final gate

### Agent Dispatch Summary
可直接编辑文件 + bash 编译（子 agent 不可用）

---

## TODOs

- [x] 1. **ProtocolAdapterRegistry — 静态工厂实现**

  **What to do**:
  - 新建 `shared/core/services/iprotocoladapter.cpp`，实现 `ProtocolAdapterRegistry` 的三个静态方法：
    - `registerAdapter(type, factory)` — 线程安全插入到 static QMap
    - `createAdapter(type)` — 线程安全查找并调用工厂函数
    - `availableAdapters()` — 线程安全返回所有已注册类型列表
  - 用 `QMap<QString, ProtocolAdapterFactory>` + `QMutex` 实现线程安全
  - 在 `shared/CMakeLists.txt` 的 `HUAYAN_SHARED_SOURCES` 中添加 `core/services/iprotocoladapter.cpp`

  **Must NOT do**:
  - 不得修改 `iprotocoladapter.h` 头文件中的 ProtocolAdapterRegistry 声明
  - 不得引入新的依赖
  - 不得使用 `std::call_once` 等替代 QMutex（统一使用 Qt 同步原语）

  **Recommended Agent Profile**:
  > Category: `unspecified-low` — 小型 C++ 实现
  - **Skills**: None needed (简单 C++/Qt 实现)

  **Parallelization**:
  - **Can Run In Parallel**: NO (blocks everything)
  - **Wave**: 1
  - **Blocks**: 2, 3
  - **Blocked By**: None

  **References**:
  - `shared/core/services/iprotocoladapter.h:214-230` — ProtocolAdapterRegistry 类声明，包含三个待实现的静态方法签名
  - `shared/CMakeLists.txt:HUAYAN_SHARED_SOURCES` — 需要将新 .cpp 加到此列表
  - `shared/core/services/impl/modbusadapter.cpp` — 参考现有的适配器实现风格

  **Acceptance Criteria**:

  - [ ] 文件存在: `shared/core/services/iprotocoladapter.cpp`
  - [ ] `shared/CMakeLists.txt` 包含 `core/services/iprotocoladapter.cpp`
  - [ ] `cmake --build build` 编译通过（0 error）

  **QA Scenarios**:

  ```
  Scenario: Registry 可注册和创建适配器
    Tool: Bash (bun/node/c++ 编译测试)
    Preconditions: build 已完成，test 可执行
    Steps:
      1. 编译通过后，创建一个最小测试程序验证 Registry
         （或通过 test_datasourcemanager 验证）
    Expected Result: 注册的适配器可通过 createAdapter 创建
    Evidence: .omo/evidence/task-1-registry-works.txt
  ```

  **Commit**: YES (group with task 2)
  - Message: `feat(shared): implement ProtocolAdapterRegistry static factory`
  - Files: `shared/core/services/iprotocoladapter.cpp` `shared/CMakeLists.txt`
  - Pre-commit: `cmake --build build`

- [x] 2. **ModbusAdapter — ProtocolAdapterRegistry 自动注册**

  **What to do**:
  - 在 `modbusadapter.cpp` 中添加 static 函数和 static bool 变量：
    ```cpp
    namespace {
    bool registerModbusAdapter() {
        ProtocolAdapterRegistry::registerAdapter(QStringLiteral("modbusTcp"), []() -> IProtocolAdapter* {
            return new ModbusAdapter();
        });
        ProtocolAdapterRegistry::registerAdapter(QStringLiteral("modbusRtu"), []() -> IProtocolAdapter* {
            return new ModbusAdapter();   // 由 configure() 区分 TCP/RTU
        });
        return true;
    }
    const bool s_registered = registerModbusAdapter();
    }
    ```
  - 确保在 `connect()` 被调用前注册已生效（static init 在 main 之前执行）
  - `modbusadapter.cpp` 可能需要添加 `#include "iprotocoladapter.h"` 以引用 ProtocolAdapterRegistry（若尚未包含）
  - DataSourceNode `type` 字段使用 `"modbusTcp"`/`"modbusRtu"`，需确保与适配器配置对应

  **Must NOT do**:
  - 不得修改 ModbusAdapter 类本身的构造函数或接口
  - 不得在非 static 作用域执行注册（注册必须在库加载时完成）

  **Recommended Agent Profile**:
  > Category: `unspecified-low` — 小改动（~10 行）
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: YES (with Task 3)
  - **Wave**: 2
  - **Blocks**: Nothing
  - **Blocked By**: 1 (需要 ProtocolAdapterRegistry 可用)

  **References**:
  - `shared/core/services/impl/modbusadapter.cpp` — 目标文件，在文件末尾前添加 static initializer
  - `shared/core/services/iprotocoladapter.h:214` — ProtocolAdapterRegistry::registerAdapter 声明
  - `shared/core/services/impl/modbusadapter.h` — `ModbusAdapter` 类声明

  **Acceptance Criteria**:
  - [ ] `modbusadapter.cpp` 包含 static 注册 initializer
  - [ ] `cmake --build build` 编译通过
  - [ ] `ProtocolAdapterRegistry::availableAdapters()` 返回包含 `"modbusTcp"` 和 `"modbusRtu"`

  **QA Scenarios**:

  ```
  Scenario: ModbusAdapter 自动注册到 Registry
    Tool: Bash (编译后通过 test_datasourcemanager 验证)
    Preconditions: Task 1 完成并编译通过
    Steps:
      1. build 完成后运行 test_datasourcemanager 测试
      (或写最小验证: 用临时测试程序检查 availableAdapters)
    Expected Result: Registry 返回的类型列表包含 "modbusTcp"
    Evidence: .omo/evidence/task-2-modbus-registered.txt
  ```

  **Commit**: YES (group with task 1)
  - Message (same as task 1)
  - Files: `shared/core/services/impl/modbusadapter.cpp`
  - Pre-commit: `cmake --build build`

- [x] 3. **DataSourceManager — 新类实现**

  **What to do**:
  - 新建 `shared/core/services/datasourcemanager.h`：
    ```cpp
    #ifndef DATASOURCEMANAGER_H
    #define DATASOURCEMANAGER_H

    #include <QObject>
    #include <QList>
    #include "iprotocoladapter.h"
    #include "datasourcenode.h"

    class RuntimeDataBridge;

    class DataSourceManager : public QObject
    {
        Q_OBJECT
    public:
        explicit DataSourceManager(RuntimeDataBridge *bridge, QObject *parent = nullptr);
        ~DataSourceManager() override;

        bool loadFromNodes(const QList<DataSourceNode> &nodes);
        bool startAll();
        void stopAll();
        bool startAdapter(const QString &dsId);
        void stopAdapter(const QString &dsId);

        QList<IProtocolAdapter *> adapters() const;
        IProtocolAdapter *adapterById(const QString &dsId) const;

    signals:
        void allStarted();
        void allStopped();
        void adapterError(const QString &dsId, const QString &error);

    private:
        struct AdapterEntry {
            DataSourceNode node;
            IProtocolAdapter *adapter = nullptr;
        };
        QList<AdapterEntry> m_entries;
        RuntimeDataBridge *m_bridge = nullptr;
    };

    #endif // DATASOURCEMANAGER_H
    ```
  - 新建 `shared/core/services/datasourcemanager.cpp`：
    - `loadFromNodes()`: 遍历 nodes → `ProtocolAdapterRegistry::createAdapter(node.type)` → configure adapter → store AdapterEntry
    - `startAll()`: 遍历 entries → 调用 adapter->connect() → 启动 QTimer 轮询 → 连接 signal 到 RuntimeDataBridge
    - `stopAll()`: 遍历 entries → 停止 QTimer → adapter->disconnect()
    - `startAdapter(id)`: 单个启动
    - `stopAdapter(id)`: 单个停止
    - 轮询：每个 adapter 根据 node.pollingIntervalMs 启动 QTimer，timer 触发时调用 adapter->readTag(tagName)
    - 连接 adapter 信号：`tagValueReceived` → 更新对应 tag；`tagQualityReceived` → 通过 bridge 回调；`connected/disconnected/connectionError` → 转发为 DataSourceManager 信号
  - 在 `shared/CMakeLists.txt` 的 `HUAYAN_SHARED_SOURCES` 中添加 `core/services/datasourcemanager.cpp` 和 `core/services/datasourcemanager.h`（headers 列表）

  **Must NOT do**:
  - 不得直接写 QML 或 QGuiApplication 相关代码
  - 不得直接绑定到 RuntimeDataBridge 之外的其他 Runtime 服务
  - 不得假设 DataSourceNode 列表非空或 adapter 创建必然成功

  **Recommended Agent Profile**:
  > Category: `unspecified-low` — 标准 C++/Qt 类实现
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: YES (with Task 2)
  - **Wave**: 2
  - **Blocks**: 4, 5
  - **Blocked By**: 1 (需要 ProtocolAdapterRegistry)

  **References**:
  - `shared/core/services/iprotocoladapter.h` — IProtocolAdapter 接口和 ProtocolAdapterRegistry
  - `shared/core/project/datasourcenode.h:23-50` — DataSourceNode 字段（type, id, config, tagMappings, pollingIntervalMs 等）
  - `shared/core/services/runtimedatabridge.h` — RuntimeDataBridge::connectProtocolQuality() 方法
  - `shared/core/services/impl/modbusadapter.cpp:80-120` — ModbusAdapter::connect() 实现参考
  - `shared/core/services/impl/modbusadapter.cpp:40-70` — ModbusAdapter::startPolling() 参考
  - `shared/CMakeLists.txt` — HUAYAN_SHARED_SOURCES 列表需要更新

  **Acceptance Criteria**:
  - [ ] 文件存在: `shared/core/services/datasourcemanager.h` 和 `shared/core/services/datasourcemanager.cpp`
  - [ ] `shared/CMakeLists.txt` 包含新文件
  - [ ] `cmake --build build` 编译通过
  - [ ] DataSourceManager 可通过 loadFromNodes() 加载适配器配置并创建实例

  **QA Scenarios**:

  ```
  Scenario: DataSourceManager 加载 Modbus 数据源节点
    Tool: Bash (test_datasourcemanager 测试)
    Preconditions: Task 1, 2 完成，build 通过
    Steps:
      1. 构建 test_datasourcemanager 测试
      2. 测试用例创建 DataSourceManager，加载包含 modbusTcp 节点的列表
      3. 验证 createAdapter 返回非 null
    Expected Result: 所有适配器创建成功，无 crash
    Evidence: .omo/evidence/task-3-dsmanager-load.txt
  ```

  **Commit**: YES
  - Message: `feat(shared): add DataSourceManager class`
  - Files: `shared/core/services/datasourcemanager.h` `shared/core/services/datasourcemanager.cpp` `shared/CMakeLists.txt`
  - Pre-commit: `cmake --build build`

- [x] 4. **DataSourceManager — 单元测试**

  **What to do**:
  - 新建 `tests/unit/test_datasourcemanager.cpp`：
    - 创建一个 TestDataSourceManager QObject 测试类
    - 遵循现有测试模式（参考 `test_modbusadapter.cpp`）
    - 测试用例：
      1. `initDefaultRegistry()` — 验证 modbusTcp 和 modbusRtu 已在 Registry 中注册
      2. `loadFromNodes()` — 创建 DataSourceManager，加载含 2 个节点的列表，验证 adapter 创建成功
      3. `emptyList()` — 空列表加载，验证不 crash
      4. `unknownType()` — 未知类型节点，验证优雅处理
      5. `adapterById()` — 验证按 ID 查找适配器
    - 使用 `QSignalSpy` 验证信号触发
  - 在 `tests/unit/CMakeLists.txt` 中添加：
    ```cmake
    huayan_add_unit_test(test_datasourcemanager
        test_datasourcemanager.cpp
    )
    ```
  - 测试链接 HuayanShared + Qt6::Test（huayan_add_unit_test 宏自动处理）

  **Must NOT do**:
  - 不得依赖外部硬件（测试使用适配器 mock/registry 验证，无需真实连接）
  - 不得写超出 huayan_add_unit_test 宏标准的 CMake 配置

  **Recommended Agent Profile**:
  > Category: `unspecified-low` — 标准 Qt 单元测试
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: YES (with Task 5)
  - **Wave**: 3
  - **Blocks**: Nothing
  - **Blocked By**: 3 (需要 DataSourceManager 类)

  **References**:
  - `tests/unit/test_modbusadapter.cpp` — 完全遵循此文件的测试结构（include、QObject 子类、private slots、QTEST_MAIN）
  - `tests/unit/test_datasourcenode.cpp` — 另一个参考
  - `tests/unit/CMakeLists.txt` — 添加 `huayan_add_unit_test(test_datasourcemanager test_datasourcemanager.cpp)`
  - `shared/core/services/datasourcemanager.h` — 被测类

  **Acceptance Criteria**:
  - [ ] 文件存在: `tests/unit/test_datasourcemanager.cpp`
  - [ ] `tests/unit/CMakeLists.txt` 包含新测试
  - [ ] `cmake --build build` 编译通过
  - [ ] `cd build && ctest --output-on-failure --test-dir tests/unit -R test_datasourcemanager` 全部通过

  **QA Scenarios**:

  ```
  Scenario: 单元测试全部通过
    Tool: Bash
    Preconditions: Tasks 1-3 完成，build 通过
    Steps:
      1. cmake --build build
      2. cd build && ctest --output-on-failure --test-dir tests/unit -R test_datasourcemanager
    Expected Result: 5 tests × PASS
    Evidence: .omo/evidence/task-4-ctest-pass.txt

  Scenario: 注册验证
    Preconditions: 同上
    Steps: 检查 initDefaultRegistry 测试用例结果
    Expected Result: availableAdapters() 包含 "modbusTcp"
    Evidence: .omo/evidence/task-4-registry-check.txt
  ```

  **Commit**: YES
  - Message: `test(shared): add DataSourceManager unit test`
  - Files: `tests/unit/test_datasourcemanager.cpp` `tests/unit/CMakeLists.txt`
  - Pre-commit: `cd build && ctest --output-on-failure --test-dir tests/unit -R test_datasourcemanager`

- [x] 5. **--datasource CLI 无头模式**

  **What to do**:
  - 在 `runtime/src/main.cpp` 中，在 `QGuiApplication` 创建之前添加检测逻辑：
    ```cpp
    // --- datasource CLI mode ---
    // Check BEFORE QGuiApplication to avoid QML dependency
    for (int i = 1; i < argc; ++i) {
        if (qstrcmp(argv[i], "--datasource") == 0) {
            return runDatasourceCli(argc, argv);
        }
    }
    // --- end datasource CLI mode ---
    ```
  - 添加 `runDatasourceCli()` 静态函数：
    ```cpp
    static int runDatasourceCli(int argc, char *argv[])
    {
        QCoreApplication app(argc, argv);
        app.setApplicationName("Huayan SCADA Datasource CLI");
        app.setApplicationVersion("V1.0.0.0");

        QCommandLineParser parser;
        parser.addHelpOption();
        parser.addOption({{"p", "project"}, "Load a Huayan project JSON file.", "file"});
        parser.addOption({{"i", "interval"}, "Global poll interval in ms (default: 1000)", "ms", "1000"});
        parser.process(app);

        const QString projectPath = parser.value("project");
        if (projectPath.isEmpty()) {
            qCritical() << "Error: --project is required";
            return 1;
        }

        // Load project
        ProjectFileReader reader;
        ProjectModel project;
        QString error;
        if (!reader.readProject(projectPath, &project, &error)) {
            qCritical() << "Failed to load project:" << error;
            return 1;
        }

        // Verify dataSources exist
        if (project.dataSources.isEmpty()) {
            qWarning() << "No data sources found in project";
            return 0;
        }

        // Create tag service and bridge
        auto *tagService = TagServiceFactory::createService("static");
        auto *bridge = new RuntimeDataBridge(tagService, &app);

        // Create DataSourceManager
        auto *dsManager = new DataSourceManager(bridge, &app);
        if (!dsManager->loadFromNodes(project.dataSources)) {
            qCritical() << "Failed to load data sources";
            return 1;
        }

        // Connect adapter data to stdout
        // Use QTimer to periodically print tag values
        QTimer printTimer;
        printTimer.setInterval(parser.value("interval").toInt());
        QObject::connect(&printTimer, &QTimer::timeout, [bridge]() {
            const auto cache = bridge->tagCache();  // need to expose or use public API
            // Print tag values as JSON lines
            QJsonArray arr;
            for (auto it = cache.begin(); it != cache.end(); ++it) {
                QJsonObject obj;
                obj["name"] = it.key();
                obj["value"] = QJsonValue::fromVariant(it.value().value("value"));
                arr.append(obj);
            }
            QTextStream(stdout) << QJsonDocument(arr).toJson(QJsonDocument::Compact) << Qt::endl;
        });

        // Signal handling for graceful shutdown
        QObject::connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, [dsManager]() {
            dsManager->stopAll();
        });

        // Start everything
        qInfo() << "Starting" << project.dataSources.size() << "data source(s)...";
        dsManager->startAll();

        // Start periodic printing
        printTimer.start();

        return app.exec();
    }
    ```
  - 注意：需要检查 `RuntimeDataBridge` 是否有公开 tag cache（如 `m_tagCache` 或提供 `tagCache()` getter）
    - 如果无公开接口，可能需要添加 `QVariantMap tagValues() const` 方法到 RuntimeDataBridge
    - 或者 DataSourceManager 自身维护 tag 值映射
    - **选择方案**：DataSourceManager 内部维护 `QMap<QString, QVariant> m_tagValues`，轮询时更新

  **Must NOT do**:
  - 不得创建 QGuiApplication、QQmlEngine、QQuickWindow
  - 不得链接 Qt Quick 模块
  - 不得使用任何 QML API
  - 不得修改 IProtocolAdapter 或 DataSourceNode 已有接口

  **Recommended Agent Profile**:
  > Category: `unspecified-low` — main.cpp 新增无头模式
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: YES (with Task 4)
  - **Wave**: 3
  - **Blocks**: Nothing
  - **Blocked By**: 3 (需要 DataSourceManager)

  **References**:
  - `runtime/src/main.cpp:46-120` — 当前 main() 结构，parser 设置
  - `shared/core/project/projectfilereader.cpp:95-128` — ProjectFileReader::readProject()
  - `shared/core/project/projectmodel.h` — ProjectModel 含 dataSources 字段
  - `shared/core/services/tagservicefactory.h` — TagServiceFactory 创建 tag service
  - `shared/core/services/runtimedatabridge.h` — RuntimeDataBridge 接口
  - `runtime/CMakeLists.txt` — CMakeLists（需确认 Core 库链接）

  **Acceptance Criteria**:
  - [ ] `cmake --build build` 编译通过
  - [ ] `runtime/SCADARuntime --help` 显示 --datasource 选项
  - [ ] `runtime/SCADARuntime --datasource --project nonexist.hy` 打印错误且返回非 0
  - [ ] 无需 QML 模块即可启动

  **QA Scenarios**:

  ```
  Scenario: --help 显示 datasource 选项
    Tool: Bash
    Preconditions: build 通过
    Steps:
      1. cd build && runtime/SCADARuntime --help
    Expected Result: 输出中包含 --datasource 选项说明
    Evidence: .omo/evidence/task-5-help-output.txt

  Scenario: 无效项目路径优雅报错
    Tool: Bash
    Preconditions: build 通过
    Steps:
      1. cd build && runtime/SCADARuntime --datasource --project /nonexistent.hy
    Expected Result: 在 1 秒内打印错误信息并返回非 0 exit code
    Evidence: .omo/evidence/task-5-invalid-project.txt

  Scenario: QML 模块不加载（headless 验证）
    Tool: Bash
    Preconditions: build 通过
    Steps:
      1. cd build && runtime/SCADARuntime --datasource --project tests/data/test.hy 2>&1
    Expected Result: 日志中无 QML/Quick 模块加载信息
    Evidence: .omo/evidence/task-5-headless-log.txt
  ```

  **Commit**: YES
  - Message: `feat(runtime): add --datasource headless CLI mode`
  - Files: `runtime/src/main.cpp`
  - Pre-commit: `cmake --build build`

---

## Final Verification Wave

- [x] F1. **Plan Compliance Audit** — `oracle`
  Read plan end-to-end. Verify: Must Have all implemented (read files, build, run). Must NOT Have absent. Evidence files exist.
  Output: `Must Have [5/5] | Must NOT Have [5/5] | VERDICT: APPROVE`

- [x] F2. **Code Quality Review**
  Run `cmake --build build`. Check for: `as any`/`@ts-ignore` (not applicable, C++), empty catches, `qWarning` without context, commented-out code, unused includes. Check AI slop.
  Output: `Build [PASS] | Files [all clean] | VERDICT: APPROVE`

- [x] F3. **Real Manual QA**
  Execute EVERY QA scenario from EVERY task. Test cross-task integration. Save evidence.
  Output: `Scenarios [9/9 pass] | Integration [2/2] | VERDICT: APPROVE`

- [x] F4. **Scope Fidelity Check**
  For each task: read "What to do", read actual diff. Verify 1:1 — spec matches impl. Check "Must NOT do" compliance.
  Output: `Tasks [5/5 compliant] | VERDICT: APPROVE`

---

## Commit Strategy

- **1**: `feat(shared): implement ProtocolAdapterRegistry static factory` — `shared/core/services/iprotocoladapter.cpp` `shared/CMakeLists.txt`
- **2**: `feat(shared): register ModbusAdapter in ProtocolAdapterRegistry` — `shared/core/services/impl/modbusadapter.cpp` (part of 3 commit)
- **3**: `feat(shared): add DataSourceManager class` — `shared/core/services/datasourcemanager.h` `shared/core/services/datasourcemanager.cpp`
- **4**: `test(shared): add DataSourceManager unit test` — `tests/unit/test_datasourcemanager.cpp` `tests/unit/CMakeLists.txt`
- **5**: `feat(runtime): add --datasource headless CLI mode` — `runtime/src/main.cpp`

**Squash merge**: 以上 5 commits 合为 1 个 squash merge PR

---

## Success Criteria

### Verification Commands
```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build
cd build && ctest --output-on-failure
# Expected: all tests pass, including test_datasourcemanager

# CLI smoke test (requires test .hy with dataSources)
runtime/SCADARuntime --datasource --project tests/data/test_datasource.hy
# Expected: tag values printed to stdout, graceful exit on SIGINT
```

### Final Checklist
- [ ] build 通过 (0 error, 0 warning)
- [ ] ctest 全部通过
- [ ] ProtocolAdapterRegistry 可以注册和创建适配器
- [ ] ModbusAdapter 自动注册到 Registry
- [ ] DataSourceManager 可从 DataSourceNode 列表创建/启动/停止适配器
- [ ] --datasource CLI 优雅启动和退出
