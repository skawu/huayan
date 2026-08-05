// Alpha 泵站资产板（正式视觉证据入口）。
// 只组合正式资产组件（HyIndustrialGlyph + HySemanticState），不持有业务控制逻辑。
import QtQuick
import Huayan.Designer.Assets 1.0

Rectangle {
    id: board
    color: "#0a1320"
    width: 1920
    height: 1080

    property int scalePct: 100

    Grid {
        anchors.centerIn: parent
        columns: 4
        spacing: 24
        Repeater {
            model: [
                { id: "alpha.pump", src: "qrc:/assets/primitives/industrial-assets/components/svg/alpha-pump.svg", state: "good" },
                { id: "alpha.tank", src: "qrc:/assets/primitives/industrial-assets/components/svg/alpha-tank.svg", state: "good" },
                { id: "alpha.valve", src: "qrc:/assets/primitives/industrial-assets/components/svg/alpha-valve.svg", state: "warning" },
                { id: "alpha.level-gauge", src: "qrc:/assets/primitives/industrial-assets/components/svg/alpha-level-gauge.svg", state: "good" },
                { id: "alpha.pressure-gauge", src: "qrc:/assets/primitives/industrial-assets/components/svg/alpha-pressure-gauge.svg", state: "critical" },
                { id: "alpha.status-light", src: "qrc:/assets/primitives/industrial-assets/components/svg/alpha-status-light.svg", state: "good" },
                { id: "alpha.control-button", src: "qrc:/assets/primitives/industrial-assets/components/svg/alpha-control-button.svg", state: "good" },
                { id: "alpha.digital-display", src: "qrc:/assets/primitives/industrial-assets/components/svg/alpha-digital-display.svg", state: "good" },
                { id: "alpha.alarm-entry", src: "qrc:/assets/primitives/industrial-assets/components/svg/alpha-alarm-entry.svg", state: "bad" },
                { id: "alpha.trend-entry", src: "qrc:/assets/primitives/industrial-assets/components/svg/alpha-trend-entry.svg", state: "good" },
                { id: "alpha.pipe-h", src: "qrc:/assets/primitives/industrial-assets/components/svg/alpha-pipe-h.svg", state: "good" },
                { id: "alpha.pipe-v", src: "qrc:/assets/primitives/industrial-assets/components/svg/alpha-pipe-v.svg", state: "good" }
            ]
            delegate: Column {
                spacing: 4
                HyIndustrialGlyph {
                    width: 160 * board.scalePct / 100
                    height: 100 * board.scalePct / 100
                    glyphSource: modelData.src
                    semanticState: modelData.state
                }
                Text {
                    text: modelData.id
                    color: "#9fb6c9"
                    font.pixelSize: 10
                    horizontalAlignment: Text.AlignHCenter
                    width: 160 * board.scalePct / 100
                }
            }
        }
    }
}
