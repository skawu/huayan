pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import "../.."

Rectangle {
    id: root

    // ---- Public API ----
    /// Current selection as flat index (-1 = none)
    readonly property int currentIndex: _computeFlatIndex()

    // ---- Ant Design dark-blue sidebar background
    color: HyPrototypeTheme.sidebarDark

    // ---- Navigation tree data
    readonly property var _tree: ({
        "点位管理": ["点位表格", "点位导入"],
        "设备管理": ["设备列表", "模板管理"],
        "报警规则": [],
        "报表中心": [],
        "系统设置": []
    })

    readonly property var _parentOrder: [
        "点位管理", "设备管理", "报警规则", "报表中心", "系统设置"
    ]

    /// Selected item key — parent name OR "parent/childName"
    property string _selectedKey: ""

    /// Expansion state (re-assign to trigger binding refresh)
    property var _expanded: ({})

    function _toggleExpand(key) {
        var next = {}
        for (var k in _expanded) next[k] = _expanded[k]
        next[key] = !_expanded[key]
        _expanded = next
    }

    function _computeFlatIndex() {
        var idx = 0
        for (var p = 0; p < _parentOrder.length; p++) {
            var parentName = _parentOrder[p]
            if (_selectedKey === parentName) return idx
            idx++
            var children = _tree[parentName] || []
            if (_expanded[parentName] === true) {
                for (var c = 0; c < children.length; c++) {
                    var childKey = parentName + "/" + children[c]
                    if (_selectedKey === childKey) return idx
                    idx++
                }
            }
        }
        return -1
    }

    Flickable {
        anchors.fill: parent
        contentWidth: parent.width
        contentHeight: navColumn.height
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        Column {
            id: navColumn
            width: root.width

            Repeater {
                id: parentRepeater
                model: root._parentOrder

                delegate: Column {
                    id: parentGroup
                    width: root.width
                    property string thisName: modelData

                    // ======== Parent Row ========
                    Rectangle {
                        width: root.width
                        height: 40
                        color: {
                            if (root._selectedKey === thisName) return HyPrototypeTheme.tableRowHover
                            if (phover.hovered) return HyPrototypeTheme.sidebarDark
                            return "transparent"
                        }

                        // Active left accent bar
                        Rectangle {
                            visible: root._selectedKey === thisName
                            width: 3
                            height: parent.height
                            color: HyPrototypeTheme.primaryBlue
                        }

                        Row {
                            anchors.fill: parent
                            anchors.leftMargin: 16
                            anchors.rightMargin: 16
                            spacing: 8

                            // Chevron
                            Text {
                                visible: (root._tree[thisName] || []).length > 0
                                text: root._expanded[thisName] === true ? "\u25BC" : "\u25B6"
                                color: root._selectedKey === thisName ? HyPrototypeTheme.primaryBlue : Qt.rgba(1,1,1,0.7)
                                font.pixelSize: 10
                                width: 12
                                anchors.verticalCenter: parent.verticalCenter
                            }

                            Text {
                                text: thisName
                                color: root._selectedKey === thisName ? HyPrototypeTheme.bgLight : Qt.rgba(1,1,1,0.7)
                                font.pixelSize: 13
                                anchors.verticalCenter: parent.verticalCenter
                            }
                        }

                        MouseArea {
                            id: phover
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                root._selectedKey = thisName
                                var kids = root._tree[thisName] || []
                                if (kids.length > 0) root._toggleExpand(thisName)
                            }
                        }
                    }

                    // ======== Children (indented 20 px beyond parent) ========
                    Column {
                        visible: root._expanded[thisName] === true
                                 && (root._tree[thisName] || []).length > 0
                        width: root.width

                        Repeater {
                            model: root._tree[thisName] || []

                            delegate: Rectangle {
                                width: root.width
                                height: 36
                                property string childKey: thisName + "/" + modelData
                                color: {
                                    if (root._selectedKey === childKey) return HyPrototypeTheme.tableRowHover
                                    if (chover.hovered) return HyPrototypeTheme.sidebarDark
                                    return "transparent"
                                }

                                // Active left accent bar
                                Rectangle {
                                    visible: root._selectedKey === childKey
                                    width: 3
                                    height: parent.height
                                    color: HyPrototypeTheme.primaryBlue
                                }

                                Text {
                                    text: modelData
                                    color: root._selectedKey === childKey ? HyPrototypeTheme.bgLight : Qt.rgba(1,1,1,0.7)
                                    font.pixelSize: 13
                                    anchors {
                                        verticalCenter: parent.verticalCenter
                                        left: parent.left
                                        leftMargin: 36
                                    }
                                }

                                MouseArea {
                                    id: chover
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: root._selectedKey = childKey
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
