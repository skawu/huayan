// 真实泵站验收场景（正式视觉证据入口）。
// 场景：水箱 → 入口管道 → 弯头 → 工业泵 → 出口管道 → 阀门 → 压力仪表 → 下游连接。
// 附加布置：液位仪表、状态灯、控制按钮、数字显示、告警入口、趋势入口。
//
// 只允许硬编码：资产 ID、版本、位置与场景状态；连接线端点全部来自 loaded item 的真实锚点。
// 设备、管网、仪表、文字、状态叠加职责分离。
// 缩放（100/75/50）通过改变场景内资产缩放与布局密度产生，画布固定 1920x1080。
import QtQuick
import QtQuick.Shapes 1.0
import Huayan.Designer.Assets 1.0

Rectangle {
    id: board
    color: "#0a1320"
    width: 1920
    height: 1080

    // 固定画布；缩放只改变资产/密度
    property int scalePct: 100
    readonly property real sceneScale: board.scalePct / 100

    // 场景状态叠加（正交维度示例：Offline + Warning + Stale + Simulated）
    readonly property var stateArgs: ({ quality: "uncertain", severity: "warning",
                                       freshness: "stale", simulation: "simulated", online: "offline" })

    // ── 场景布局（归一化定位，随 sceneScale 缩放）────────────
    // 每个资产的 x/y/width/height 由硬编码场景位置决定

    // 设备层
    HyAssetLoader {
        id: tank
        x: 120 * board.sceneScale
        y: 220 * board.sceneScale
        width: 220 * board.sceneScale
        height: 165 * board.sceneScale
        assetId: "alpha.tank"
        assetVersion: "1.0.0"
    }
    HyAssetLoader {
        id: elbowIn
        x: 350 * board.sceneScale
        y: 200 * board.sceneScale
        width: 90 * board.sceneScale
        height: 90 * board.sceneScale
        assetId: "alpha.elbow"
        assetVersion: "1.0.0"
    }
    HyAssetLoader {
        id: pipeInlet
        x: 440 * board.sceneScale
        y: 200 * board.sceneScale
        width: 220 * board.sceneScale
        height: 90 * board.sceneScale
        assetId: "alpha.pipe-h"
        assetVersion: "1.0.0"
    }
    HyAssetLoader {
        id: pump
        x: 680 * board.sceneScale
        y: 170 * board.sceneScale
        width: 200 * board.sceneScale
        height: 130 * board.sceneScale
        assetId: "alpha.pump"
        assetVersion: "1.0.0"
    }
    HyAssetLoader {
        id: pipeOutlet
        x: 900 * board.sceneScale
        y: 210 * board.sceneScale
        width: 220 * board.sceneScale
        height: 90 * board.sceneScale
        assetId: "alpha.pipe-h"
        assetVersion: "1.0.0"
    }
    HyAssetLoader {
        id: valve
        x: 1130 * board.sceneScale
        y: 195 * board.sceneScale
        width: 130 * board.sceneScale
        height: 100 * board.sceneScale
        assetId: "alpha.valve"
        assetVersion: "1.0.0"
    }
    HyAssetLoader {
        id: pressureGauge
        x: 1280 * board.sceneScale
        y: 165 * board.sceneScale
        width: 120 * board.sceneScale
        height: 120 * board.sceneScale
        assetId: "alpha.pressure-gauge"
        assetVersion: "1.0.0"
    }
    HyAssetLoader {
        id: pipeDown
        x: 1430 * board.sceneScale
        y: 210 * board.sceneScale
        width: 90 * board.sceneScale
        height: 220 * board.sceneScale
        assetId: "alpha.pipe-v"
        assetVersion: "1.0.0"
    }

    // 仪表 / 信号 / 操作 / 入口层
    HyAssetLoader {
        id: levelGauge
        x: 180 * board.sceneScale
        y: 420 * board.sceneScale
        width: 80 * board.sceneScale
        height: 140 * board.sceneScale
        assetId: "alpha.level-gauge"
        assetVersion: "1.0.0"
    }
    HyAssetLoader {
        id: statusLight
        x: 620 * board.sceneScale
        y: 340 * board.sceneScale
        width: 60 * board.sceneScale
        height: 60 * board.sceneScale
        assetId: "alpha.status-light"
        assetVersion: "1.0.0"
    }
    HyAssetLoader {
        id: controlButton
        x: 720 * board.sceneScale
        y: 340 * board.sceneScale
        width: 90 * board.sceneScale
        height: 60 * board.sceneScale
        assetId: "alpha.control-button"
        assetVersion: "1.0.0"
    }
    HyAssetLoader {
        id: digitalDisplay
        x: 1040 * board.sceneScale
        y: 340 * board.sceneScale
        width: 150 * board.sceneScale
        height: 70 * board.sceneScale
        assetId: "alpha.digital-display"
        assetVersion: "1.0.0"
    }
    HyAssetLoader {
        id: alarmEntry
        x: 620 * board.sceneScale
        y: 560 * board.sceneScale
        width: 90 * board.sceneScale
        height: 70 * board.sceneScale
        assetId: "alpha.alarm-entry"
        assetVersion: "1.0.0"
    }
    HyAssetLoader {
        id: trendEntry
        x: 760 * board.sceneScale
        y: 560 * board.sceneScale
        width: 90 * board.sceneScale
        height: 70 * board.sceneScale
        assetId: "alpha.trend-entry"
        assetVersion: "1.0.0"
    }

    // pump 状态叠加（真实语义状态：Offline + Warning + Stale + Simulated）
    HySemanticState {
        id: pumpStateBadge
        anchors.top: pump.top
        anchors.topMargin: 4
        anchors.horizontalCenter: pump.horizontalCenter
        quality: board.stateArgs.quality
        severity: board.stateArgs.severity
        freshness: board.stateArgs.freshness
        simulation: board.stateArgs.simulation
        online: board.stateArgs.online
        scale: 100
    }

    // 设备标签
    Text { x: tank.x; y: tank.y + tank.height + 6 * board.sceneScale; text: "水箱"; color: "#9fb6c9"; font.pixelSize: 11 * board.sceneScale }
    Text { x: pump.x; y: pump.y + pump.height + 6 * board.sceneScale; text: "工业泵"; color: "#9fb6c9"; font.pixelSize: 11 * board.sceneScale }
    Text { x: valve.x; y: valve.y + valve.height + 6 * board.sceneScale; text: "出口阀"; color: "#9fb6c9"; font.pixelSize: 11 * board.sceneScale }
    Text { x: pressureGauge.x; y: pressureGauge.y - 16 * board.sceneScale; text: "压力仪表"; color: "#9fb6c9"; font.pixelSize: 11 * board.sceneScale }
    Text { x: levelGauge.x; y: levelGauge.y + levelGauge.height + 4 * board.sceneScale; text: "液位"; color: "#9fb6c9"; font.pixelSize: 10 * board.sceneScale }
    Text { x: digitalDisplay.x; y: digitalDisplay.y + digitalDisplay.height + 4 * board.sceneScale; text: "流量: 42.5 m³/h"; color: "#9fb6c9"; font.pixelSize: 10 * board.sceneScale }

    // ── 连接线层（端点全部来自真实锚点）──────────────────────
    Canvas {
        id: connectors
        anchors.fill: parent
        z: 1
        // 由锚点坐标生成线段；anchorPoint 返回相对 item 左上角的归一化坐标
        function pX(item, anchorName) {
            var pt = item.anchorPoint(anchorName)
            return item.x + pt.x
        }
        function pY(item, anchorName) {
            var pt = item.anchorPoint(anchorName)
            return item.y + pt.y
        }
        function line(x1, y1, x2, y2, color, width) {
            ctx.strokeStyle = color
            ctx.lineWidth = width
            ctx.beginPath()
            ctx.moveTo(x1, y1)
            ctx.lineTo(x2, y2)
            ctx.stroke()
        }
        onPaint: {
            ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)
            var c = "#4dd0e1"
            // 水箱 outletBottom → 弯头（进）
            line(pX(tank, "outletBottom"), pY(tank, "outletBottom"), pX(elbowIn, "inlet"), pY(elbowIn, "inlet"), c, 3 * board.sceneScale)
            // 弯头 outlet → 水平入口管 inlet
            line(pX(elbowIn, "outlet"), pY(elbowIn, "outlet"), pX(pipeInlet, "inlet"), pY(pipeInlet, "inlet"), c, 3 * board.sceneScale)
            // 入口管 outlet → 泵 inlet
            line(pX(pipeInlet, "outlet"), pY(pipeInlet, "outlet"), pX(pump, "inlet"), pY(pump, "inlet"), c, 3 * board.sceneScale)
            // 泵 outlet → 出口管 inlet
            line(pX(pump, "outlet"), pY(pump, "outlet"), pX(pipeOutlet, "inlet"), pY(pipeOutlet, "inlet"), c, 3 * board.sceneScale)
            // 出口管 outlet → 阀 inlet
            line(pX(pipeOutlet, "outlet"), pY(pipeOutlet, "outlet"), pX(valve, "inlet"), pY(valve, "inlet"), c, 3 * board.sceneScale)
            // 阀 outlet → 压力仪表 port
            line(pX(valve, "outlet"), pY(valve, "outlet"), pX(pressureGauge, "port"), pY(pressureGauge, "port"), c, 3 * board.sceneScale)
            // 压力仪表 → 下游垂直管（由压力仪表右侧向下游）
            line(pX(pressureGauge, "port") + 120 * board.sceneScale, pY(pressureGauge, "port"),
                 pX(pipeDown, "outlet"), pY(pipeDown, "outlet"), c, 3 * board.sceneScale)
        }
        // 场景缩放变化时重绘连接线
        Connections {
            target: board
            function onScalePctChanged() { connectors.requestPaint() }
        }
    }
}
