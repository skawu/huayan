// 语义状态矩阵（视觉证据入口）：展示正交维度组合与非颜色提示。
import QtQuick
import Huayan.Designer.Assets 1.0

Rectangle {
    id: root
    color: "#0a1320"
    width: 1920
    height: 1080

    Grid {
        anchors.centerIn: parent
        columns: 4
        spacing: 20
        Repeater {
            model: [
                { q: "good", s: "none", f: "live", sim: "real", o: "online" },
                { q: "uncertain", s: "none", f: "live", sim: "real", o: "online" },
                { q: "bad", s: "none", f: "live", sim: "real", o: "online" },
                { q: "good", s: "warning", f: "live", sim: "real", o: "online" },
                { q: "good", s: "critical", f: "live", sim: "real", o: "online" },
                { q: "good", s: "none", f: "stale", sim: "real", o: "online" },
                { q: "good", s: "none", f: "live", sim: "simulated", o: "online" },
                { q: "good", s: "none", f: "live", sim: "real", o: "offline" },
                { q: "bad", s: "critical", f: "stale", sim: "simulated", o: "offline" },
                { q: "uncertain", s: "warning", f: "stale", sim: "real", o: "online" },
                { q: "bad", s: "warning", f: "live", sim: "real", o: "online" },
                { q: "good", s: "critical", f: "stale", sim: "simulated", o: "offline" }
            ]
            delegate: Column {
                spacing: 4
                HySemanticState {
                    quality: modelData.q
                    severity: modelData.s
                    freshness: modelData.f
                    simulation: modelData.sim
                    online: modelData.o
                }
                Text {
                    text: modelData.q + "/" + modelData.s + "/" + modelData.f + "/" + modelData.sim + "/" + modelData.o
                    color: "#9fb6c9"
                    font.pixelSize: 9
                }
            }
        }
    }
}
