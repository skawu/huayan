#ifndef HUAYAN_IEC61499_ADAPTER_PROJECTDOCUMENTMODELADAPTER_H
#define HUAYAN_IEC61499_ADAPTER_PROJECTDOCUMENTMODELADAPTER_H

#include <QJsonArray>
#include <QJsonObject>
#include <QVector>

class DeviceModel;
class ProjectDocument;
struct FBTypeDefinition;
class FBTypeRegistry;
class SIFBRegistry;

/// @brief ProjectDocument ↔ IEC 61499 DeviceModel 桥接适配器
///
/// 负责 ProjectDocument JSON 与 IEC 61499 DeviceModel / FBTypeRegistry 之间的
/// 双向转换。适配器不持有状态，所有方法均为静态工具方法。
///
/// 三层桥接：
///   1. DeviceModel ↔ ProjectDocument::deviceModel（完整设备层级）
///   2. FBTypeDefinition 集合 ↔ ProjectDocument::fbTypes（类型定义导出/导入）
///   3. extractFromDocument — 一键提取（便捷方法）
///
/// 使用方式：
/// @code
///   // 写入：DeviceModel → ProjectDocument
///   ProjectDocument doc;
///   doc.deviceModel = ProjectDocumentModelAdapter::deviceModelToJson(device);
///   QJsonArray fbArr = ProjectDocumentModelAdapter::fbTypesToJson(registry, sifbReg);
///   doc.fbTypes[QStringLiteral("entries")] = fbArr;
///
///   // 读取：ProjectDocument → DeviceModel + 类型注册
///   DeviceModel *m = ProjectDocumentModelAdapter::deviceModelFromJson(doc.deviceModel);
///   ProjectDocumentModelAdapter::fbTypesFromJson(registry, fbArr);
/// @endcode
class ProjectDocumentModelAdapter
{
public:
    ProjectDocumentModelAdapter() = delete;

    // ── DeviceModel ↔ ProjectDocument JSON 桥接 ──────────────────

    /// @brief 将 DeviceModel 序列化为 ProjectDocument::deviceModel 格式
    ///
    /// 内部调用 Serializer::serialize()，然后包裹一层 {"deviceModel": ...} 键。
    /// @param model 非空 DeviceModel 指针
    /// @return 包含 "deviceModel" 键的 QJsonObject，model 为 nullptr 时返回空对象
    static QJsonObject deviceModelToJson(const DeviceModel *model);

    /// @brief 从 ProjectDocument::deviceModel 格式反序列化为 DeviceModel
    ///
    /// 内部从 {"deviceModel": ...} 中提取内层对象，交给 Serializer::deserialize()。
    /// @param json ProjectDocument::deviceModel（外部 "deviceModel" 包裹格式）
    /// @return 新创建的 DeviceModel 指针（调用者负责生命周期），失败返回 nullptr
    static DeviceModel *deviceModelFromJson(const QJsonObject &json);

    // ── FBType 定义桥接 ──────────────────────────────────────────

    /// @brief 将 FBTypeRegistry + SIFBRegistry 合并导出为 JSON 数组
    ///
    /// 合并 registry.registeredTypes() 和 sifbRegistry.builtInTypes()，
    /// 然后调用 Serializer::serializeFBTypeDefinitions()。
    /// @param registry     通用 FB 类型注册中心
    /// @param sifbRegistry SIFB 类型注册中心（仅提取 builtInTypes）
    /// @return 包含所有类型定义的 QJsonArray（匹配 ProjectDocument::fbTypes 格式）
    static QJsonArray fbTypesToJson(
        const FBTypeRegistry &registry,
        const SIFBRegistry &sifbRegistry);

    /// @brief 从 JSON 数组反序列化并注册到 FBTypeRegistry
    ///
    /// 内部调用 Serializer::deserializeFBTypeDefinitions()，
    /// 然后通过 registry.loadFromDefinitions() 注册所有有效类型。
    /// @param registry 目标注册中心（将被修改）
    /// @param json     类型定义数组
    static void fbTypesFromJson(
        FBTypeRegistry &registry,
        const QJsonArray &json);

    // ── 完整文档桥接（便捷方法）───────────────────────────────────

    /// @brief 一次性从 ProjectDocument 提取 DeviceModel 和 FBTypeDefinition 集合
    ///
    /// 分别读取 doc.deviceModel（QJsonObject）和 doc.fbTypes（QJsonObject），
    /// 调用对应的序列化/反序列化方法完成提取。
    /// @param doc            已加载的 ProjectDocument
    /// @param outDeviceModel 输出：新创建的 DeviceModel 指针（调用者负责生命周期），无数据时为 nullptr
    /// @param outFbTypes     输出：提取的 FBTypeDefinition 列表，无数据时为空
    /// @return 至少提取了一项数据时返回 true
    static bool extractFromDocument(
        const ProjectDocument &doc,
        DeviceModel *&outDeviceModel,
        QVector<FBTypeDefinition> &outFbTypes);
};

#endif // HUAYAN_IEC61499_ADAPTER_PROJECTDOCUMENTMODELADAPTER_H
