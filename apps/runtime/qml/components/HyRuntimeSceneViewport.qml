pragma ComponentBehavior: Bound

import QtQuick

import "../theme" as Theme
Item {
    property var tokens: Theme.HyDesignTokens
    id: root

    required property var sceneRoot
    required property real viewportX
    required property real viewportY
    required property real designWidth
    required property real designHeight
    required property real stageScale
    required property bool hasCurrentPage
    required property color pageColor
    required property color themeSoftLine
    required property bool showingValidationLayout
    required property Component validationTemplate
    required property var themeObject
    property var runtimeStageHost: validationStage ? validationStage.stageHost : null

    // B3 (PR #3097): do NOT set `anchors.fill: parent` here. This component is a
    // direct child of a Row in HyRuntimeScene.qml, where fill/left/right/... anchors
    // are forbidden ("Row will not function"). The caller supplies width/height;
    // the inner delegates can still anchor to this Item as their own parent.
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: tokens.pageSurfaceDeep }
            GradientStop { position: 0.65; color: tokens.pageSurfaceDeep }
            GradientStop { position: 1.0; color: tokens.pageSurfaceDeep }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: tokens.pageSurfaceDeep
        opacity: 0.42
    }

    Rectangle {
        x: root.viewportX
        y: root.viewportY
        width: Math.max(root.designWidth * root.stageScale, root.hasCurrentPage ? 320 : 0)
        height: Math.max(root.designHeight * root.stageScale, root.hasCurrentPage ? 200 : 0)
        color: tokens.pageSurfaceDeep
        border.width: root.hasCurrentPage ? 1 : 0
        border.color: tokens.pageSurfacePanelRaised
        clip: true
        visible: root.hasCurrentPage

        HyRuntimeValidationStage {
            id: validationStage
            anchors.fill: parent
            pageColor: root.pageColor
            themeSoftLine: root.themeSoftLine
            designWidth: root.designWidth
            designHeight: root.designHeight
            stageScale: root.stageScale
            showingValidationLayout: root.showingValidationLayout
            validationTemplate: root.validationTemplate
            themeObject: root.themeObject
        }
    }

    DragHandler {
        target: null
        acceptedButtons: Qt.MiddleButton
        property real startPanX: 0
        property real startPanY: 0

        onActiveChanged: {
            if (active) {
                startPanX = root.sceneRoot.panX
                startPanY = root.sceneRoot.panY
            }
        }
        onTranslationChanged: {
            root.sceneRoot.panX = startPanX + translation.x
            root.sceneRoot.panY = startPanY + translation.y
        }
    }

    WheelHandler {
        target: null
        onWheel: function(event) {
            if (event.angleDelta.y > 0) {
                root.sceneRoot.zoomIn()
            } else if (event.angleDelta.y < 0) {
                root.sceneRoot.zoomOut()
            }
        }
    }
}
