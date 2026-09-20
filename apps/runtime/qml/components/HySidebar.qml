pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

/*!
    \qmltype HySidebar
    \inqmlmodule Huayan.Runtime
    \brief Dark left-side navigation sidebar with collapsible page groups.

    Reads a page list from \c .hy projectDocument.pages[] and displays them
    grouped by role prefix with collapsible tree headers. Emits
    \l pageSelected when a page item is clicked.

    Properties identical to the existing component conventions — Item root,
    property-based API, signal-based interaction.
*/
import "../theme" as Theme
Item {
    property var tokens: Theme.HyDesignTokens {}
    id: root

    // ── Public API ──

    /*! Array of page objects from \c activeProjectModel.pages[].
        Each page must have at least \c id and \c title fields.
        Optional \c role field is used for grouping (e.g. "global-overview"). */
    property var pages: []

    /*! Currently selected page \c id; the corresponding sidebar item
        gets the accent highlight. */
    property string currentPageId: ""

    /*! Sidebar width in pixels. */
    property int sidebarWidth: 200

    /*! Emitted when the user clicks a page item in the sidebar.
        \param pageId The \c id of the selected page. */
    signal pageSelected(string pageId)

    // ── Dimensions ──
    implicitWidth: sidebarWidth
    implicitHeight: parent ? parent.height : 800

    // ── Internal state ──
    property var _expandedGroups: ({})
    // Counter to force re-evaluation of _flatItems when groups are toggled
    property int _rebuildCounter: 0

    // ── Group label mapping (role prefix → display name) ──
    readonly property var _groupLabels: ({
        "global":     "系统总览",
        "equipment":  "设备监控",
        "quality":    "质量安全",
        "process":    "工艺流程",
        "video":      "视频监控",
        "alarm":      "告警信息",
        "trend":      "趋势分析",
        "overview":   "总览视图",
        "detail":     "详细视图",
        "other":      "其他页面"
    })

    // ── Color palette (dark sidebar theme) ──
    readonly property color _bgColor:           tokens.colorBgBase
    readonly property color _bgHeader:          tokens.colorBgPanel
    readonly property color _bgItemHover:       tokens.colorBorderSoft
    readonly property color _bgItemSelected:    tokens.pageSurfaceDeep
    readonly property color _accentColor:       tokens.chartSeries5
    readonly property color _textColor:         tokens.colorTextPrimary
    readonly property color _textMuted:         tokens.pageTextMuted
    readonly property color _dividerColor:      tokens.colorBorderSoft

    // ── Build flat item list from pages + expanded state ──
    readonly property var _flatItems: {
        // Capture dependencies
        var _rebuild = root._rebuildCounter
        var _pages = root.pages || []

        // Ensure expanded state exists for all groups
        var groups = {}
        for (var i = 0; i < _pages.length; ++i) {
            var page = _pages[i]
            if (!page || !page.id) continue
            var role = page.role || ""
            var prefix = role.split("-")[0] || "other"
            if (!groups[prefix]) {
                var label = root._groupLabels[prefix] || prefix.charAt(0).toUpperCase() + prefix.slice(1)
                groups[prefix] = { key: prefix, label: label, pages: [] }
                if (root._expandedGroups[prefix] === undefined) {
                    root._expandedGroups[prefix] = true
                }
            }
            groups[prefix].pages.push(page)
        }

        // Build flat list: group headers interspersed with page items
        var items = []
        var groupKeys = Object.keys(groups)
        groupKeys.sort()
        for (var g = 0; g < groupKeys.length; ++g) {
            var gk = groupKeys[g]
            var grp = groups[gk]
            items.push({ type: "header", groupKey: gk, label: grp.label })

            if (root._expandedGroups[gk]) {
                for (var p = 0; p < grp.pages.length; ++p) {
                    var pg = grp.pages[p]
                    items.push({
                        type: "page",
                        pageId: pg.id,
                        title: pg.title || pg.id,
                        groupKey: gk
                    })
                }
            }
        }

        return items
    }

    // ── Toggle group expansion ──
    function _toggleGroup(groupKey) {
        if (root._expandedGroups[groupKey] !== undefined) {
            root._expandedGroups[groupKey] = !root._expandedGroups[groupKey]
        } else {
            root._expandedGroups[groupKey] = false
        }
        root._rebuildCounter++
    }

    // ════════════════════════════════════════════════════════════════
    // Layer 1 – Background
    // ════════════════════════════════════════════════════════════════

    Rectangle {
        anchors.fill: parent
        color: root._bgColor

        // Right border / divider
        Rectangle {
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 1
            color: root._dividerColor
        }
    }

    // ════════════════════════════════════════════════════════════════
    // Layer 2 – Header area
    // ════════════════════════════════════════════════════════════════

    Rectangle {
        id: headerArea
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 52
        color: root._bgHeader

        Text {
            anchors.left: parent.left
            anchors.leftMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            text: "页面导航"
            color: root._textColor
            font.pixelSize: 13
            font.bold: true
            font.family: "Microsoft YaHei"
        }

        // Bottom divider
        Rectangle {
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            height: 1
            color: root._dividerColor
        }
    }

    // ════════════════════════════════════════════════════════════════
    // Layer 3 – Navigation list
    // ════════════════════════════════════════════════════════════════

    ListView {
        id: navList
        anchors.top: headerArea.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.topMargin: 4

        model: root._flatItems
        delegate: navDelegate
        clip: true

        ScrollBar.vertical: ScrollBar {
            policy: ScrollBar.AsNeeded
            active: true
        }

        // Empty state
        Text {
            anchors.centerIn: parent
            visible: navList.count === 0
            text: "暂无页面"
            color: root._textMuted
            font.pixelSize: 12
        }
    }

    // ── Delegate for header and page items ──
    Component {
        id: navDelegate

        Item {
            id: delegateRoot
            required property var model

            width: navList.width
            height: model.type === "header" ? 30 : 34

            property var itemData: model

            // ═══════════════════════════════════════════════════════
            // Group header
            // ═══════════════════════════════════════════════════════
            Rectangle {
                visible: itemData.type === "header"
                anchors.fill: parent
                color: "transparent"

                Text {
                    anchors.left: parent.left
                    anchors.leftMargin: 12
                    anchors.verticalCenter: parent.verticalCenter
                    text: itemData.groupKey && root._expandedGroups[itemData.groupKey] !== false ? "▼" : "▶"
                    color: root._textMuted
                    font.pixelSize: 9
                    font.family: "Microsoft YaHei"
                }

                Text {
                    anchors.left: parent.left
                    anchors.leftMargin: 28
                    anchors.verticalCenter: parent.verticalCenter
                    text: itemData.label || ""
                    color: root._textColor
                    font.pixelSize: 11
                    font.bold: true
                    font.family: "Microsoft YaHei"
                }

                MouseArea {
                    anchors.fill: parent
                    anchors.leftMargin: -4
                    onClicked: root._toggleGroup(itemData.groupKey)
                    cursorShape: Qt.PointingHandCursor
                }
            }

            // ═══════════════════════════════════════════════════════
            // Page item
            // ═══════════════════════════════════════════════════════
            Rectangle {
                visible: itemData.type === "page"
                anchors.fill: parent

                color: {
                    if (itemData.pageId === root.currentPageId) return root._bgItemSelected
                    if (pageMouse.containsMouse) return root._bgItemHover
                    return "transparent"
                }

                // Left accent bar on selected page
                Rectangle {
                    anchors.left: parent.left
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    width: 3
                    color: itemData.pageId === root.currentPageId ? root._accentColor : "transparent"
                }

                Text {
                    anchors.left: parent.left
                    anchors.leftMargin: 28
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.right: parent.right
                    anchors.rightMargin: 12
                    text: itemData.title || ""
                    color: itemData.pageId === root.currentPageId ? root._accentColor : root._textColor
                    font.pixelSize: 12
                    font.bold: itemData.pageId === root.currentPageId
                    font.family: "Microsoft YaHei"
                    elide: Text.ElideRight
                }

                MouseArea {
                    id: pageMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: root.pageSelected(itemData.pageId)
                    cursorShape: Qt.PointingHandCursor
                }
            }
        }
    }
}
