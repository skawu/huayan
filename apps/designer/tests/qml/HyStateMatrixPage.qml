pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Window
import Huayan.DesignSystem

// 仅用于测试与验收的 1920×1080 状态矩阵页面（非产品页面，允许尺寸/坐标等非样式测试数据）。
// 展示每类基础控件在各状态（含 Default/Hover/Pressed/Selected/Disabled/Read-only/Focused/Error）
// 下的外观，并为可键盘聚焦控件（focusBtn/focusTf）与事件驱动态（hoverBtn/pressBtn）设置 objectName，
// 由 evidence 渲染程序驱动真实事件后截图。
Window {
    id: root
    width: 1920
    height: 1080
    title: "Huayan.DesignSystem 状态矩阵"
    color: HyTheme.surfaceCanvas
    visible: true

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyTokens.spaceLg
        spacing: HyTokens.spaceLg

        Text {
            text: "Huayan.DesignSystem · 状态矩阵 (1920×1080 · 浅色 Designer Alpha)"
            color: HyTheme.textPrimary
            font.family: HyTheme.fontFamily
            font.pixelSize: HyTheme.fontSizeWorkspaceTitle
            font.weight: HyTheme.fontWeightTitle
        }

        GridLayout {
            columns: 2
            rowSpacing: HyTokens.spaceLg
            columnSpacing: HyTokens.spaceLg
            Layout.fillWidth: true
            Layout.fillHeight: true

            // ── Buttons ──
            HyPanel {
                title: "Button"
                Layout.fillWidth: true
                Layout.fillHeight: true
                RowLayout {
                    spacing: HyTokens.spaceMd
                    ColumnLayout { spacing: 2; Text { text: "primary"; color: HyTheme.textSecondary; font.family: HyTheme.fontFamily; font.pixelSize: HyTheme.fontSizeCaption } HyButton { text: "确定" } }
                    ColumnLayout { spacing: 2; Text { text: "disabled"; color: HyTheme.textSecondary } HyButton { text: "禁用"; enabled: false } }
                    ColumnLayout { spacing: 2; Text { text: "secondary"; color: HyTheme.textSecondary } HyButton { text: "次级"; variant: "secondary" } }
                    ColumnLayout { spacing: 2; Text { text: "ghost"; color: HyTheme.textSecondary } HyButton { text: "幽灵"; variant: "ghost" } }
                    ColumnLayout { spacing: 2; Text { text: "loading"; color: HyTheme.textSecondary } HyButton { text: "保存"; busy: true } }
                    ColumnLayout { spacing: 2; Text { text: "focused"; color: HyTheme.textSecondary } HyButton { objectName: "focusBtn"; text: "聚焦" } }
                    ColumnLayout { spacing: 2; Text { text: "hover"; color: HyTheme.textSecondary } HyButton { objectName: "hoverBtn"; text: "悬停" } }
                    ColumnLayout { spacing: 2; Text { text: "pressed"; color: HyTheme.textSecondary } HyButton { objectName: "pressBtn"; text: "按下" } }
                }
            }

            // ── ToolButton ──
            HyPanel {
                title: "ToolButton"
                Layout.fillWidth: true
                Layout.fillHeight: true
                RowLayout {
                    spacing: HyTokens.spaceMd
                    ColumnLayout { spacing: 2; Text { text: "default"; color: HyTheme.textSecondary } HyToolButton { text: "工具" } }
                    ColumnLayout { spacing: 2; Text { text: "selected"; color: HyTheme.textSecondary } HyToolButton { text: "选中"; checkable: true; checked: true } }
                    ColumnLayout { spacing: 2; Text { text: "selected+pressed"; color: HyTheme.textSecondary } HyToolButton { objectName: "selPressTool"; text: "选中按下"; checkable: true; checked: true } }
                    ColumnLayout { spacing: 2; Text { text: "disabled"; color: HyTheme.textSecondary } HyToolButton { text: "禁用"; enabled: false } }
                }
            }

            // ── TextField ──
            HyPanel {
                title: "TextField"
                Layout.fillWidth: true
                Layout.fillHeight: true
                RowLayout {
                    spacing: HyTokens.spaceMd
                    ColumnLayout { spacing: 2; Text { text: "default"; color: HyTheme.textSecondary } HyTextField { placeholder: "名称" } }
                    ColumnLayout { spacing: 2; Text { text: "focused"; color: HyTheme.textSecondary } HyTextField { objectName: "focusTf"; placeholder: "聚焦" } }
                    ColumnLayout { spacing: 2; Text { text: "disabled"; color: HyTheme.textSecondary } HyTextField { placeholder: "禁用"; enabled: false } }
                    ColumnLayout { spacing: 2; Text { text: "readonly"; color: HyTheme.textSecondary } HyTextField { text: "只读值"; readOnly: true } }
                    ColumnLayout { spacing: 2; Text { text: "error"; color: HyTheme.textSecondary } HyTextField { text: "bad"; error: true; errorText: "格式错误" } }
                }
            }

            // ── List / Table ──
            HyPanel {
                title: "List Item / Table Cell"
                Layout.fillWidth: true
                Layout.fillHeight: true
                RowLayout {
                    spacing: HyTokens.spaceMd
                    ColumnLayout { spacing: 2; Text { text: "list default"; color: HyTheme.textSecondary } HyListItemDelegate { text: "节点" } }
                    ColumnLayout { spacing: 2; Text { text: "list selected"; color: HyTheme.textSecondary } HyListItemDelegate { text: "选中节点"; selected: true } }
                    ColumnLayout { spacing: 2; Text { text: "list disabled"; color: HyTheme.textSecondary } HyListItemDelegate { text: "禁用"; enabled: false } }
                    ColumnLayout { spacing: 2; Text { text: "cell default"; color: HyTheme.textSecondary } HyTableCellDelegate { text: "值" } }
                    ColumnLayout { spacing: 2; Text { text: "cell selected"; color: HyTheme.textSecondary } HyTableCellDelegate { text: "选中"; selected: true } }
                    ColumnLayout { spacing: 2; Text { text: "cell disabled"; color: HyTheme.textSecondary } HyTableCellDelegate { text: "禁用"; enabled: false } }
                    ColumnLayout { spacing: 2; Text { text: "cell readonly"; color: HyTheme.textSecondary } HyTableCellDelegate { text: "只读"; editable: false } }
                }
            }

            // ── Tab / Tag / Badge ──
            HyPanel {
                title: "Tab / Tag / Badge"
                Layout.fillWidth: true
                Layout.fillHeight: true
                ColumnLayout {
                    spacing: HyTokens.spaceSm
                    RowLayout {
                        spacing: HyTokens.spaceMd
                        ColumnLayout { spacing: 2; Text { text: "tab default"; color: HyTheme.textSecondary } HyTabItem { text: "概览" } }
                        ColumnLayout { spacing: 2; Text { text: "tab selected"; color: HyTheme.textSecondary } HyTabItem { text: "数据"; selected: true } }
                        ColumnLayout { spacing: 2; Text { text: "tab disabled"; color: HyTheme.textSecondary } HyTabItem { text: "禁用"; enabled: false } }
                    }
                    RowLayout {
                        spacing: HyTokens.spaceMd
                        ColumnLayout { spacing: 2; Text { text: "tag 工业语义 (8)"; color: HyTheme.textSecondary } RowLayout { spacing: HyTokens.spaceXs; HyTag { text: "正常"; tone: "good" } HyTag { text: "不确定"; tone: "uncertain" } HyTag { text: "坏值"; tone: "bad" } HyTag { text: "警告"; tone: "warning" } HyTag { text: "严重"; tone: "critical" } HyTag { text: "过期"; tone: "stale" } HyTag { text: "模拟"; tone: "simulated" } HyTag { text: "离线"; tone: "offline" } HyTag { text: "禁用"; tone: "good"; enabled: false } } }
                        ColumnLayout { spacing: 2; Text { text: "badge 工业语义 (8)"; color: HyTheme.textSecondary } RowLayout { spacing: HyTokens.spaceXs; HyBadge { text: "3"; tone: "neutral" } HyBadge { text: "12"; tone: "good" } HyBadge { text: "2"; tone: "uncertain" } HyBadge { text: "4"; tone: "bad" } HyBadge { text: "5"; tone: "warning" } HyBadge { text: "1"; tone: "critical" } HyBadge { text: "6"; tone: "stale" } HyBadge { text: "7"; tone: "simulated" } HyBadge { text: "0"; tone: "offline" } } }
                    }
                }
            }

            // ── Panel elevation / Dialog ──
            HyPanel {
                title: "Panel elevation / Dialog surface"
                Layout.fillWidth: true
                Layout.fillHeight: true
                RowLayout {
                    spacing: HyTokens.spaceMd
                    ColumnLayout { spacing: 2; Text { text: "elevation 1/2/3"; color: HyTheme.textSecondary } RowLayout { spacing: HyTokens.spaceMd; HyPanel { width: 120; height: 70; elevation: 1 } HyPanel { width: 120; height: 70; elevation: 2 } HyPanel { width: 120; height: 70; elevation: 3 } } }
                    ColumnLayout { spacing: 2; Text { text: "dialog preview"; color: HyTheme.textSecondary } Item { width: 280; height: 150; HyDialogSurface { anchors.fill: parent; title: "确认"; HyButton { text: "确定" } } } }
                }
            }
        }
    }
}
