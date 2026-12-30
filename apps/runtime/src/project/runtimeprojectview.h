#pragma once

// #983：canonical ProjectDocument → Runtime Qt **只读派生视图**。
//
// 语义边界（HR-02 冻结目标 2 + 非范围）：
//   * 视图是 cache/view，**不是**工程 Authority，也**不是**第二持久化根；
//   * 本模块不读文件、不写文件、不调用 legacy 读取/转换、不构造 IdentityMap；
//   * 只把 canonical `content` 的 opaque slot（presentation/data/monitoring）原样
//     投影为 Qt 值域，供既有 QML/服务消费；不改变、不重编码 canonical 事实。

#include <huayan/domain/engineering/ProjectDocument.h>

#include <QVariantMap>

namespace huayan::runtime {

/// canonical → Runtime QML/服务视图（flat model 形状）。
///
/// 取值来源：
///   * 稳定标量 ← canonical `metadata`（id/name/description）；
///   * entryPageId / designResolution / pages / theme ← `content.presentation`；
///   * processTopology（仅存在工艺边时）← 派生逐页、只读、非法页整批拒绝；
///   * tags / dataSources                              ← `content.data`；
///   * alarmRules / trendConfig                        ← `content.monitoring`。
///
/// slot 缺失或为空对象时对应键**不存在**（视图不自造默认值、不回落 legacy 语义）。
[[nodiscard]] QVariantMap
runtimeProjectView(const huayan::domain::engineering::ProjectDocument& doc);

/// 视图 Authority 标识（证据与测试锚点）：显式声明视图来自 canonical document。
[[nodiscard]] const char* runtimeProjectViewAuthorityToken() noexcept;

}  // namespace huayan::runtime
