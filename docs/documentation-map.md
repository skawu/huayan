# 华颜 V1 文档导航

本文档提供华颜 V1 文档体系的导航索引。

## 1. 开始这里

| 文档 | 说明 |
| --- | --- |
| [README.md](../README.md) | 仓库概述 |
| [README_CN.md](../README_CN.md) | 仓库概述（中文） |

## 2. 产品总纲

| 文档 | 说明 |
| --- | --- |
| [product-vision-and-target-state-v1.md](product/product-vision-and-target-state-v1.md) | 产品愿景与目标状态 |
| [epics-and-milestones-v1.md](product/epics-and-milestones-v1.md) | 史诗级目标与阶段节点 |
| [version-roadmap-v1.md](product/version-roadmap-v1.md) | 版本规划 |
| [v1-release-readiness.md](product/v1-release-readiness.md) | V1 首发交付准备状态 |

## 3. 业务架构

| 文档 | 说明 |
| --- | --- |
| [repository-structure-v1-map.md](architecture/repository-structure-v1-map.md) | 仓库结构 V1 映射 |
| [business-tech-directory-mapping-v1.md](architecture/business-tech-directory-mapping-v1.md) | 业务技术目录映射 |

## 4. 技术架构

| 文档 | 说明 |
| --- | --- |
| [technical-architecture-v1.md](architecture/technical-architecture-v1.md) | 技术架构 V1 |
| [system-architecture-v1.md](architecture/system-architecture-v1.md) | 系统架构 |
| [device-connectivity-and-protocol-strategy-v1.md](architecture/device-connectivity-and-protocol-strategy-v1.md) | 设备连接与协议策略 |
| [component-catalog.md](architecture/component-catalog.md) | 组件目录 |
| [core-services.md](architecture/core-services.md) | 核心服务 |
| [project-model-v1.md](architecture/project-model-v1.md) | 项目模型 V1 |
| [component-metadata-backbone.md](architecture/component-metadata-backbone.md) | 组件元数据骨干 |

## 5. 系统架构（详细）

| 文档 | 说明 |
| --- | --- |
| [project-loading.md](architecture/project-loading.md) | 项目加载 |
| [runtime-page-assembly.md](architecture/runtime-page-assembly.md) | 运行时页面组装 |
| [runtime-bindings.md](architecture/runtime-bindings.md) | 运行时绑定 |
| [runtime-actions.md](architecture/runtime-actions.md) | 运行时动作 |
| [tag-service-backends.md](architecture/tag-service-backends.md) | 标签服务后端 |
| [widget-meta-and-factory.md](architecture/widget-meta-and-factory.md) | 组件元数据与工厂 |
| [designer-project-model-alignment.md](architecture/designer-project-model-alignment.md) | Designer 项目模型对齐 |
| [build-and-resource-layout.md](architecture/build-and-resource-layout.md) | 构建与资源布局 |

## 6. 版本规划与发布

| 文档 | 说明 |
| --- | --- |
| [version-roadmap-v1.md](product/version-roadmap-v1.md) | 版本规划 |
| [release-gates-v1.md](release/release-gates-v1.md) | 封版依据 |
| [v1-release-readiness.md](product/v1-release-readiness.md) | V1 首发交付准备状态 |

## 7. 开发者指南

| 文档 | 说明 |
| --- | --- |
| [v1-build-run-package-guide.md](developer/v1-build-run-package-guide.md) | V1 构建运行打包指南 |
| [application-entry-and-launch-flow.md](architecture/application-entry-and-launch-flow.md) | 应用入口与启动流程 |
| [document-encoding-policy.md](architecture/document-encoding-policy.md) | 文档编码策略 |
| [validation-evidence-policy.md](architecture/validation-evidence-policy.md) | 验证证据策略 |

## 8. 用户文档

**V1.0.0.0 暂不提供独立用户文档**，交付时由现场培训替代。

## 9. 设计规范

| 文档 | 说明 |
| --- | --- |
| [industrial-asset-guidelines.md](design/industrial-asset-guidelines.md) | 工业资产设计指南 |
| [product-visual-baseline.md](design/product-visual-baseline.md) | 产品视觉基线 |

## 10. Schema 定义

| 文档 | 说明 |
| --- | --- |
| [project-schema.md](schema/project-schema.md) | 项目 Schema |
| [page-schema.md](schema/page-schema.md) | 页面 Schema |

## 11. IEC 61499 / 4diac 研究

| 文档 | 说明 |
| --- | --- |
| [iec61499-4diac-integration-roadmap-v1.md](architecture/iec61499-4diac-integration-roadmap-v1.md) | IEC 61499/4diac 集成路线图 |

## 12. 安装部署策略

| 文档 | 说明 |
| --- | --- |
| [install-deploy-package-strategy.md](architecture/install-deploy-package-strategy.md) | 安装部署打包策略 |

## 13. 平台工作流

| 文档 | 说明 |
| --- | --- |
| [platform-workstreams-v1.md](architecture/platform-workstreams-v1.md) | 平台工作流 V1 |

## 14. 过程归档

| 文档 | 说明 |
| --- | --- |
| [过程记录归档](../archive/process/) | 包含历史过程记录、阶段审计、迁移记录等 |

**注意**：归档目录包含已完成的阶段记录和历史文档，这些文档仅供参考，不再维护。

## 15. 文档结构

```

## 17. 工程验收基线

- 顶层工程验收统一使用顶层 `build/`，不再接受 `build/xxx` 子目录作为正式验收路径。
- 正式构建链：`cmake -S . -B build`、`cmake --build build --parallel 4`、`cmake --install build`。
- 正式运行链：`tools/validation/smoke/Invoke-DesignerSmoke.ps1`、`tools/validation/smoke/Invoke-RuntimeSmoke.ps1`。
- 正式样例验收链：Runtime 必须能加载 `examples/projects/v1/huayan-v1-baseline.huayan.json`。
- 正式交付链：`tools/product/Invoke-ProductPipeline.ps1`、ZIP package、编码检查。
docs/
├── documentation-map.md      # 本文档 - 文档导航
├── product/                  # 产品文档
│   ├── product-vision-and-target-state-v1.md
│   ├── epics-and-milestones-v1.md
│   ├── version-roadmap-v1.md
│   └── v1-release-readiness.md
├── architecture/            # 技术架构文档
│   ├── repository-structure-v1-map.md
│   ├── business-tech-directory-mapping-v1.md
│   ├── technical-architecture-v1.md
│   ├── system-architecture-v1.md
│   ├── device-connectivity-and-protocol-strategy-v1.md
│   └── ...
├── developer/               # 开发者指南
│   └── v1-build-run-package-guide.md
├── design/                 # 设计规范
│   ├── industrial-asset-guidelines.md
│   └── product-visual-baseline.md
├── schema/                 # Schema 定义
│   ├── project-schema.md
│   └── page-schema.md
├── release/                # 发布文档
│   └── release-gates-v1.md
├── archive/                # 归档目录
│   └── process/           # 过程归档
│       ├── component-metadata-integration-phase-*.md
│       ├── configuration-loop-phase-*.md
│       └── ...
└── validation/             # 验证文档
    └── archive/
```

## 16. 贡献指南

### 16.1 新增文档

1. 确定文档属于哪个分类
2. 在对应目录下创建文档
3. 更新本文档 `documentation-map.md`

### 16.2 修改文档

1. 确保修改后文档内容准确
2. 更新文档的修订日期
3. 如有必要，更新相关文档的引用

### 16.3 归档文档

1. 将文档移动到 `archive/process/` 目录
2. 在归档目录的 `README.md` 中添加记录
3. 更新 `documentation-map.md` 中的链接
