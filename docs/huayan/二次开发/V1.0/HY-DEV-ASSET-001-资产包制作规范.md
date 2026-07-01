# 资产包制作规范

> 文档编码：HY-DEV-ASSET-001  
> 文档名称：资产包制作规范  
> 版本号：V1.0  
> 修订内容：初次编写  
> 状态：正式发布  
> 适用范围：Huayan 组件资产、对象模板、页面模板、规则模板、接入模板、设备套件和行业模板制作  
> 更新日期：2026-07-01

## 1. 文档目的

本文档定义 Huayan V1.0 资产包制作规则，用于指导组件资产、对象模板、页面模板、规则模板、接入模板、设备套件和行业模板的制作、版本化、导入、导出、实例化和发布追溯。

## 2. 资产与资产包关系

| 概念 | 定义 | 主责服务 |
|---|---|---|
| EngineeringAsset | 最小可复用资产单元 | `hy-service-engineering-asset` |
| AssetPackage | 多个资产的版本化集合 | `hy-service-engineering-asset` |
| DeviceKit | 设备套件，AssetPackage 的一种类型 | `hy-service-engineering-asset` |
| IndustryTemplate | 行业模板，AssetPackage 的一种类型 | `hy-service-engineering-asset` |

## 3. 资产类型

| 资产类型 | 说明 | 实例化结果 |
|---|---|---|
| `component-asset` | 组件资产 | PageModel、BindingModel、ResourceRef |
| `object-template` | 对象模板 | ObjectModel |
| `tag-template` | 点位模板 | TagModel |
| `page-template` | 页面模板 | PageModel、BindingModel |
| `rule-template` | 规则模板 | RuleModel、EventModel |
| `adapter-template` | 接入模板 | AdapterMappingModel |
| `device-kit` | 设备套件 | ObjectModel、TagModel、ActionModel、AlarmModel、TrendModel、PageModel、AdapterMappingModel |
| `industry-template` | 行业模板 | ProjectDocument、ProjectModel、AssetReference |

## 4. AssetManifest 结构

| 字段 | 说明 |
|---|---|
| `schemaVersion` | Manifest Schema 版本。 |
| `packageId` | 资产包 ID。 |
| `packageName` | 资产包名称。 |
| `packageType` | 资产包类型。 |
| `packageVersion` | 资产包版本。 |
| `assets` | 包含的 EngineeringAsset 列表。 |
| `dependencies` | 依赖的其它资产包。 |
| `resources` | 资源文件引用。 |
| `compatibility` | 兼容性声明。 |
| `entry` | 可实例化入口。 |

## 5. 设备套件制作规则

设备套件必须包含：

1. 对象模板；
2. 点位模板；
3. 动作模板；
4. 告警模板；
5. 趋势模板；
6. 页面模板或页面片段；
7. 接入模板；
8. 版本兼容信息。

设备套件加入工程后必须实例化为 ProjectModel 中的具体模型对象，不得以未实例化模板直接进入运行逻辑。

## 6. 行业模板制作规则

行业模板必须包含：

1. 工程初始化结构；
2. 场景模板；
3. 设备套件引用；
4. 页面模板；
5. 规则模板；
6. 接入模板；
7. 默认发布结构；
8. 模型校验规则声明。

行业模板可直接用于创建工程。创建工程后，模板内容实例化为 ProjectDocument 和 ProjectModel，模板来源以 AssetReference 形式保留。

## 7. 版本规则

资产包采用语义版本。主版本不兼容，次版本向后兼容，修订版本用于缺陷修复。跨主版本升级必须经过版本治理服务兼容检查。

## 8. 导入导出规则

| 操作 | 要求 |
|---|---|
| 导入 | 校验 Manifest、资源引用、依赖、版本兼容和资产 ID。 |
| 导出 | 生成 Manifest、资源清单、校验结果和版本信息。 |
| 实例化 | 生成工程模型对象和 AssetReference。 |
| 删除 | V1.0 不物理删除已被工程引用的资产包，只允许废弃。 |

## 9. 测试要求

1. Manifest 校验；
2. 资源引用校验；
3. 版本兼容校验；
4. 设备套件实例化测试；
5. 行业模板创建工程测试；
6. 导入导出一致性测试；
7. 发布包追溯测试。

## 10. V1.0 不支持范围

1. 不支持未登记资产类型；
2. 不支持资产包跨主版本自动无提示升级；
3. 不支持已被工程引用资产包的物理删除；
4. 不支持资产包内任意脚本执行；
5. 不支持资产包绕过模型校验直接发布。

## 11. 修订记录

| 版本号 | 修订内容 | 日期 |
|---|---|---|
| V1.0 | 初次编写 | 2026-07-01 |
