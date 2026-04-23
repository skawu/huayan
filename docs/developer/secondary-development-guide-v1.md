# 华颜 V1 二次开发指南

## 1. 概述

本文档旨在为华颜 V1 开源工业 SCADA 系统的二次开发提供指导，包括系统架构、开发环境搭建、代码结构、扩展点等内容。

## 2. 系统架构

华颜 V1 采用分层架构，主要包括以下几层：

### 2.1 Designer 层

- 负责工程编辑、样例打开/保存、组件插入、属性编辑
- 产出 `ProjectDocument`
- 不直接承担设备接入逻辑

### 2.2 Runtime 层

- 负责页面渲染、BindingModel/ActionModel 执行
- 读取 `ProjectDocument`
- 通过 `RuntimeDataBridge` 统一读取/写回点位

### 2.3 Shared/Core 层

- ProjectDocument / ProjectModel / PageModel / WidgetInstanceModel
- ComponentMetadata / WidgetFactory
- TagService / RuntimeDataBridge

### 2.4 未来设备接入层

- 当前版本只立边界，不实现真实协议
- 未来 OPC UA / Modbus TCP / 其它协议适配器统一接在 Runtime 数据桥接层之下

## 3. 开发环境搭建

### 3.1 依赖项

- Qt 6.8.3 或更高版本
- CMake 3.20 或更高版本
- C++17 兼容的编译器
- Git

### 3.2 环境配置

1. **安装 Qt**：从 Qt 官网下载并安装 Qt 6.8.3，选择 MinGW 或 MSVC 编译器
2. **安装 CMake**：从 CMake 官网下载并安装 CMake 3.20 或更高版本
3. **安装 Git**：从 Git 官网下载并安装 Git
4. **克隆代码**：使用 Git 克隆华颜 V1 代码库
5. **配置环境变量**：将 Qt 和 CMake 的 bin 目录添加到系统环境变量

### 3.3 构建项目

```bash
# 清理旧的构建目录
rm -rf build

# 配置项目
cmake -B build -S . -G "Visual Studio 17 2022" -A x64

# 构建项目
cmake --build build

# 安装项目
cmake --install build
```

## 4. 代码结构

### 4.1 主要目录

| 目录 | 说明 |
| --- | --- |
| `designer/` | Designer 模块，负责工程编辑 |
| `runtime/` | Runtime 模块，负责页面渲染 |
| `shared/` | 共享模块，包含核心服务和数据模型 |
| `examples/` | 示例工程和样例 |
| `docs/` | 文档 |
| `tests/` | 测试代码 |
| `tools/` | 工具脚本 |

### 4.2 核心服务

| 服务 | 说明 | 位置 |
| --- | --- | --- |
| ITagService | 点位数据管理与订阅分发 | `shared/core/services/itagservice.h` |
| RuntimeDataBridge | 为 Runtime/QML 提供统一的数据访问入口 | `shared/core/services/runtimedatabridge.h` |
| MockTagService | 模拟点位服务，用于测试 | `shared/core/services/mocktagservice.h` |
| StaticTagService | 静态点位服务，从文件或项目中加载点位 | `shared/core/services/statictagservice.h` |
| TagServiceFactory | 点位服务工厂，根据配置创建不同的点位服务 | `shared/core/services/tagservicefactory.h` |

### 4.3 数据模型

| 模型 | 说明 | 位置 |
| --- | --- | --- |
| ProjectDocument | 工程文档，包含完整的工程信息 | `shared/core/project/projectdocument.h` |
| ProjectModel | 工程模型，包含工程的基本信息和页面 | `shared/core/project/projectmodel.h` |
| PageModel | 页面模型，包含页面的基本信息和组件 | `shared/core/project/pagemodel.h` |
| WidgetInstanceModel | 组件实例模型，包含组件的基本信息和属性 | `shared/core/project/widgetinstancemodel.h` |
| ComponentMetadata | 组件元数据，包含组件的描述和属性 | `shared/core/metadata/componentmetadata.h` |

## 5. 扩展点

### 5.1 组件扩展

1. **创建新组件**：在 `designer/qml/components` 目录下创建新的 QML 组件
2. **注册组件**：在 `shared/core/metadata/componentmetadata.cpp` 中注册组件元数据
3. **添加到组件库**：在 Designer 的组件库中添加新组件

### 5.2 服务扩展

1. **实现新的点位服务**：继承 `ITagService` 接口，实现新的点位服务
2. **注册点位服务**：在 `TagServiceFactory` 中注册新的点位服务
3. **实现协议适配器**：在未来设备接入层中实现新的协议适配器

### 5.3 页面模板扩展

1. **创建新模板**：在 `runtime/qml/templates` 目录下创建新的页面模板
2. **注册模板**：在 `RuntimeTemplateResolver.js` 中注册新的模板

## 6. 数据桥接使用指南

### 6.1 RuntimeDataBridge 概述

`RuntimeDataBridge` 是连接 QML 界面与点位服务的桥梁，为 QML 提供统一的数据访问入口。它具有以下功能：

- 点位值的内存态管理
- 基础订阅/读取接口
- 给 Runtime/QML 提供统一访问入口
- 隔离设备协议层

### 6.2 在 QML 中使用 RuntimeDataBridge

```qml
// 检查 runtimeDataBridge 是否可用
readonly property var tagSignalSourceRef: (typeof runtimeDataBridge !== "undefined" && runtimeDataBridge)
                                          ? runtimeDataBridge
                                          : ((typeof tagManager !== "undefined" && tagManager) ? tagManager : null)

// 使用 runtimeDataBridge 获取点位值
function syncTagValue(target) {
    if (!target || !target.tagName || !tagServiceRef || !"tagValue" in target) {
        return
    }

    if (tagServiceRef.hasTag(target.tagName)) {
        target.tagValue = tagServiceRef.getTagValue(target.tagName)
    }
}

// 监听点位值变化
Connections {
    target: sceneRoot.tagSignalSourceRef ? sceneRoot.tagSignalSourceRef : null
    ignoreUnknownSignals: true

    function onTagValueChanged(name, newValue) {
        // 处理点位值变化
    }
}
```

### 6.3 在 C++ 中使用 RuntimeDataBridge

```cpp
// 创建点位服务
ITagService *tagService = new MockTagService(&app);

// 创建 RuntimeDataBridge
RuntimeDataBridge *runtimeDataBridge = new RuntimeDataBridge(tagService, &app);

// 将 runtimeDataBridge 设置为 QML 上下文属性
engine.rootContext()->setContextProperty("runtimeDataBridge", runtimeDataBridge);

// 使用 runtimeDataBridge 获取点位值
QVariant value = runtimeDataBridge->getTagValue("test_tag");

// 更新点位值
runtimeDataBridge->updateTagValue("test_tag", 123);
```

## 7. 测试指南

### 7.1 测试目录结构

```
tests/
├── unit/             # 单元测试
├── integration/      # 集成测试
├── e2e/              # 端到端测试
└── README.md         # 测试目录说明
```

### 7.2 运行测试

```bash
# 运行单元测试
cd build
cmake --build . --target unit_tests
ctest -R unit_tests

# 运行集成测试
cd build
cmake --build . --target integration_tests
ctest -R integration_tests

# 运行端到端测试
cd tools/test
./run_e2e_tests.sh
```

### 7.3 编写测试

1. **单元测试**：测试单个函数或类的功能，确保其行为符合预期
2. **集成测试**：测试多个模块之间的交互，确保它们能够正确协作
3. **端到端测试**：测试完整的用户场景，确保系统能够正常工作

## 8. 常见问题与解决方案

### 8.1 构建问题

- **Qt 未找到**：确保 Qt 环境变量已正确配置，或在 CMake 命令中指定 Qt 路径
- **编译器不兼容**：确保使用的编译器与 Qt 版本兼容
- **依赖项缺失**：确保所有依赖项都已正确安装

### 8.2 运行问题

- **QML 组件未找到**：确保 QML 文件路径正确，或在 QML 导入路径中添加正确的路径
- **点位服务初始化失败**：检查点位服务配置是否正确，或尝试使用不同的点位服务
- **设备连接失败**：检查设备地址、端口、协议类型等配置是否正确

### 8.3 扩展问题

- **组件注册失败**：确保组件元数据注册正确，且组件文件路径存在
- **服务注册失败**：确保在 TagServiceFactory 中正确注册了新的点位服务
- **模板解析失败**：确保在 RuntimeTemplateResolver.js 中正确注册了新的模板

## 9. 最佳实践

### 9.1 代码规范

- 遵循 Qt 代码风格
- 使用 C++17 特性
- 避免使用废弃的 API
- 确保代码可读性和可维护性

### 9.2 性能优化

- 减少 QML 中的绑定数量
- 合理使用缓存
- 避免在主线程中执行耗时操作
- 优化数据采集频率

### 9.3 安全最佳实践

- 避免在 QML 中直接处理敏感数据
- 验证所有用户输入
- 使用加密通信
- 限制设备访问权限

## 10. 结论

华颜 V1 开源工业 SCADA 系统提供了灵活、可扩展的架构，支持二次开发和定制。通过本文档的指导，您可以快速上手华颜 V1 的开发，实现自己的功能扩展和定制需求。