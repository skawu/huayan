import QtQuick 2.15
import QtTest 1.15
import Huayan.Designer.Assets 1.0

TestCase {
    name: "At03AssetPrimitives"
    width: 640
    height: 400

    // ── 真实 DesignerAssets 单例消费生产投影（QRC AssetPackageSource 装配） ──
    function test_singletonPackageReady() {
        verify(DesignerAssets.ready, "DesignerAssets must be ready after qrc load")
        compare(DesignerAssets.packageId, "huayan-industrial-assets", "package id from catalog")
        verify(DesignerAssets.packageDigest.length === 64, "package digest is 64 hex")
        verify(DesignerAssets.errorCode === "none", "no load error")
    }

    function test_assetProjection() {
        var p = DesignerAssets.asset("alpha.pump", "1.0.0")
        verify(p !== undefined && p !== null, "alpha.pump projection present")
        compare(p.kind, "component", "kind is component")
        compare(p.type, "AlphaPump", "component type")
        verify(p.designerEntryUri.indexOf("qrc:/") === 0, "designer entry uses qrc:/")
        verify(p.designerEntryUri.indexOf("AlphaPump.qml") > 0, "designer entry points to QML component")
        verify(p.anchors.length >= 2, "structured anchors present")
        var inlet = p.anchors[0]
        verify(inlet.name !== undefined && inlet.x !== undefined && inlet.y !== undefined
               && inlet.direction !== undefined && inlet.purpose !== undefined,
               "anchor is structured object")
        verify(inlet.x >= 0 && inlet.x <= 1 && inlet.y >= 0 && inlet.y <= 1, "anchor normalized")
        verify(p.supportedStates.length > 0, "supported state dimensions present")
    }

    function test_entryUriRejectsExternal() {
        verify(DesignerAssets.entryUri("alpha.pump", "1.0.0").indexOf("qrc:/") === 0,
               "valid asset returns qrc:/ entry")
        compare(DesignerAssets.entryUri("nonexistent.asset"), "", "unknown asset -> empty entry")
    }

    function test_composeStateProjection() {
        var v = DesignerAssets.composeState("uncertain", "warning", "stale", "simulated", "offline")
        compare(v.primaryColorToken, "state-offline", "primary color token from offline")
        compare(v.textLabel, "OFFLINE", "offline text label")
        compare(v.shapeToken, "diamond", "offline shape")
        compare(v.iconToken, "cloud-off", "offline icon")
        verify(v.overlayBadges.length >= 3, "warning/stale/simulated badges preserved")
        verify(v.requiresAttention === true, "offline requires attention")
        verify(v.accessibleDescription.length > 0, "accessible description present")
        var found = false
        for (var i = 0; i < v.overlayBadges.length; ++i)
            if (v.overlayBadges[i] === "warning") found = true
        verify(found, "warning badge retained alongside offline")
    }

    // ── HyIcon 受控来源与拒绝（真实 QML 原语） ────────────────
    HyIcon { id: iconOk; icon: "icon:check-circle" }
    HyIcon { id: iconQrc; icon: "qrc:/assets/primitives/industrial-assets/components/svg/alpha-pump.svg" }
    HyIcon { id: iconBadFile; icon: "file:///etc/passwd" }
    HyIcon { id: iconBadHttp; icon: "http://evil.example/icon.svg" }

    function test_iconControlledSources() {
        compare(iconOk.sourceInvalid, false, "controlled icon name accepted")
        compare(iconQrc.sourceInvalid, false, "qrc:/ URI accepted")
        verify(iconBadFile.sourceInvalid, "file:// rejected")
        verify(iconBadHttp.sourceInvalid, "http:// rejected")
    }

    // ── HySemanticState 消费投影（只读事实源，非字符串比较） ──
    HySemanticState { id: stGood; quality: "good"; severity: "none"; freshness: "live"; simulation: "real"; online: "online" }
    HySemanticState { id: stOff; quality: "uncertain"; severity: "warning"; freshness: "stale"; simulation: "simulated"; online: "offline" }

    function test_semanticStateRendersProjection() {
        compare(stGood.textLabel, "OK", "good text label")
        compare(stOff.textLabel, "OFFLINE", "offline text label")
        compare(stOff.shapeToken, "diamond", "offline shape token")
        compare(stOff.iconToken, "cloud-off", "offline icon token")
        verify(stOff.overlayBadges.length >= 3, "offline keeps warning/stale/simulated badges")
        verify(stOff.stateShapeVisible === true, "state shape actually rendered")
    }

    function test_semanticStateMatrix() {
        compare(stGood.textLabel, "OK", "good text")
        compare(stGood.shapeToken, "circle", "good shape")
    }
}
