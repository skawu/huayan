import QtQuick 2.15
import QtTest 1.15
import Huayan.Designer.Assets 1.0

TestCase {
    name: "At03AssetPrimitives"
    width: 480
    height: 320

    // HyIcon import smoke
    HyIcon { id: icon; icon: "qrc:/assets/primitives/industrial-assets/components/svg/alpha-pump.svg" }
    // HyAssetLoader 状态矩阵
    HyAssetLoader { id: loader; loadState: "ready" }
    // HyIndustrialGlyph
    HyIndustrialGlyph { id: glyph; glyphSource: "qrc:/assets/primitives/industrial-assets/components/svg/alpha-pump.svg"; anchorIds: ["inlet","outlet"] }
    // HySemanticState 组合矩阵
    HySemanticState { id: stateGood; quality: "good" }
    HySemanticState { id: stateBad; quality: "bad" }
    HySemanticState { id: stateCrit; severity: "critical" }
    HySemanticState { id: stateStale; freshness: "stale" }
    HySemanticState { id: stateSim; simulation: "simulated" }
    HySemanticState { id: stateOffline; online: "offline" }

    function test_importSmoke() {
        compare(icon.implicitWidth, 24, "HyIcon implicit size")
        compare(stateGood.textLabel, "OK", "good text label")
        verify(stateGood.colorToken.startsWith("#"), "good color token is a color value")
    }

    function test_assetLoaderStates() {
        loader.loadState = "missing"
        compare(loader.errorCode, "missing", "loader error code exposed")
        loader.loadState = "corrupt"
        compare(loader.errorCode, "corrupt", "corrupt state")
        loader.loadState = "incompatible"
        compare(loader.errorCode, "incompatible", "incompatible state")
    }

    function test_semanticStateMatrix() {
        compare(stateBad.textLabel, "BAD", "bad non-color text")
        verify(stateBad.shapeToken !== "circle", "bad shape differs")
        verify(stateBad.iconName.length > 0, "bad icon present")
        compare(stateCrit.textLabel.indexOf("CRIT") >= 0, true, "critical text")
        compare(stateStale.textLabel.indexOf("STALE") >= 0, true, "stale text")
        compare(stateSim.textLabel.indexOf("SIM") >= 0, true, "simulated text")
        compare(stateOffline.textLabel, "OFFLINE", "offline text")
        compare(stateOffline.shapeToken, "diamond", "offline shape")
    }

    function test_noColorCues() {
        // 关键状态必须存在非颜色提示：文本标签随状态改变
        verify(stateGood.textLabel !== stateBad.textLabel, "text label distinguishes good/bad")
        verify(stateOffline.textLabel !== stateGood.textLabel, "offline distinguished by text")
    }
}
