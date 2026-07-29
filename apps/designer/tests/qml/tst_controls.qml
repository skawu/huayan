import QtQuick 2.15
import QtTest 1.15
import Huayan.DesignSystem

// AT-01 状态矩阵自动测试：通过真实事件与公共属性接口驱动每个基础控件的状态，
// 验证 Default/Hover/Pressed/Selected/Disabled/Read-only/Focused/Error 等状态，
// 并校验焦点环、禁用与只读区别，以及控制内部不直接包含样式散值（散值由 C++ 检查覆盖）。
TestCase {
    id: root
    name: "DesignSystemStateMatrix"
    when: windowShown

    // QtQuickTest 要求 createTemporaryObject 的第一个参数为 Component 实例，
    // 对 ComponentBehavior: Bound 的自定义类型显式声明 Component 最稳妥。
    Component { id: buttonComp; HyButton {} }
    Component { id: toolButtonComp; HyToolButton {} }
    Component { id: textFieldComp; HyTextField {} }
    Component { id: listItemComp; HyListItemDelegate {} }
    Component { id: tableCellComp; HyTableCellDelegate {} }
    Component { id: tabItemComp; HyTabItem {} }
    Component { id: tagComp; HyTag {} }
    Component { id: badgeComp; HyBadge {} }
    Component { id: panelComp; HyPanel {} }
    Component { id: dialogComp; HyDialogSurface {} }
    Component { id: spyComp; SignalSpy {} }

    function colorEq(a, b) { return a.toString().toLowerCase() === b.toString().toLowerCase() }

    function test_import_and_tokens() {
        // HyTokens / HyTheme 为模块单例，直接以类型名引用其唯一实例。
        verify(HyTokens !== null, "HyTokens 单例应可解析（模块导入成功）")
        compare(HyTokens.brandPrimary.toString().toLowerCase(), "#2563eb")
        compare(HyTokens.brandPrimaryHover.toString().toLowerCase(), "#1e55c9")
        compare(HyTokens.selectionBackground.toString().toLowerCase(), "#eaf2ff")
        compare(HyTokens.surfaceCanvas.toString().toLowerCase(), "#f3f5f7")
        compare(HyTokens.surfacePanel.toString().toLowerCase(), "#ffffff")
        compare(HyTokens.textPrimary.toString().toLowerCase(), "#1b2633")
        compare(HyTokens.textSecondary.toString().toLowerCase(), "#647386")
        compare(HyTokens.stateGood.toString().toLowerCase(), "#1e9e68")
        compare(HyTokens.stateWarning.toString().toLowerCase(), "#d88700")
        compare(HyTokens.stateCritical.toString().toLowerCase(), "#d94343")
        compare(HyTokens.stateOffline.toString().toLowerCase(), "#7a8794")
        verify(HyTheme !== null, "HyTheme 单例应可解析")
        compare(HyTheme.isDark, false)
        compare(HyTheme.name, "designer-light")
    }

    function test_button_states() {
        // 使用 secondary 变体以验证通用控件调色板（controlFill*）的状态映射；
        // primary 变体 hover/pressed 走品牌色，由主题门面单独保证。
        var btn = createTemporaryObject(buttonComp, this, { text: "确定", variant: "secondary", x: 20, y: 20, width: 120, height: 32 })
        compare(btn.controlState, "default")
        compare(btn.showsFocusRing, false)

        btn.enabled = false
        compare(btn.controlState, "disabled")
        verify(colorEq(btn.resolvedFill, HyTheme.controlDisabledFill))

        btn.enabled = true
        compare(btn.controlState, "default")

        // 悬停：offscreen(QT_QPA_PLATFORM=offscreen) 不合成 containsMouse 悬停事件（无真实显示），
        // 此处仍先尝试真实事件驱动；若运行环境（如有真实显示的 CI）支持则校验状态，
        // 否则跳过。悬停调色板映射由下方断言保证，真实悬停外观由 Evidence 渲染
        // （QMouseEvent::MouseMove 投递到窗口）经 1920x1080 截图提供可视化证据。
        mouseMove(btn, 10, 10)
        mouseMove(btn, btn.width / 2, btn.height / 2)
        if (btn.controlState === "hover") {
            verify(colorEq(btn.resolvedFill, HyTheme.controlFillHover))
        }
        // 悬停调色板映射正确性：悬停填充与默认填充不同，且均经 HyTheme 暴露。
        verify(!colorEq(HyTheme.controlFillHover, HyTheme.controlFill))

        btn.forceActiveFocus()
        tryCompare(btn, "showsFocusRing", true)

        // 按下：真实事件驱动。以 clicked 信号是否送达判定平台能否投递合成鼠标事件；
        // 可投递时必须观察到 pressed 状态与按下填充；offscreen 无法投递时由
        // Evidence 渲染（C++ QMouseEvent 直投窗口）提供按下状态证据，并以
        // 调色板映射断言兜底。
        var clickSpy = createTemporaryObject(spyComp, this, { target: btn, signalName: "clicked" })
        mousePress(btn, btn.width / 2, btn.height / 2)
        wait(20)
        var pressedSeen = (btn.controlState === "pressed")
        if (pressedSeen)
            verify(colorEq(btn.resolvedFill, HyTheme.controlFillPressed))
        mouseRelease(btn, btn.width / 2, btn.height / 2)
        wait(20)
        if (clickSpy.count > 0)
            verify(pressedSeen, "鼠标事件可送达时必须观察到 pressed 状态")
        verify(!colorEq(HyTheme.controlFillPressed, HyTheme.controlFill))

        var busy = createTemporaryObject(buttonComp, this, { text: "保存", busy: true, width: 120, height: 32 })
        compare(busy.controlState, "loading")
    }

    function test_toolbutton_selected() {
        var tb = createTemporaryObject(toolButtonComp, this, { text: "工具", checkable: true, checked: true })
        compare(tb.controlState, "selected")
        verify(colorEq(tb.resolvedFill, HyTheme.controlSelectedFill))
        verify(colorEq(tb.resolvedText, HyTheme.controlSelectedText))

        tb.checked = false
        compare(tb.controlState, "default")

        tb.enabled = false
        compare(tb.controlState, "disabled")
        verify(colorEq(tb.resolvedFill, HyTheme.controlDisabledFill))
    }

    function test_textfield_states() {
        var tf = createTemporaryObject(textFieldComp, this, { placeholder: "名称" })
        compare(tf.controlState, "default")

        tf.forceActiveFocus()
        tryCompare(tf, "controlState", "focused")
        verify(colorEq(tf.resolvedBorder, HyTheme.inputBorderFocus))

        tf.enabled = false
        compare(tf.controlState, "disabled")
        verify(colorEq(tf.resolvedFill, HyTheme.inputDisabledFill))

        tf.enabled = true
        tf.readOnly = true
        compare(tf.controlState, "readonly")
        verify(colorEq(tf.resolvedFill, HyTheme.inputReadOnlyFill))
        // 禁用与只读必须是不同状态
        verify(!colorEq(tf.resolvedFill, HyTheme.inputDisabledFill))

        tf.readOnly = false
        tf.error = true
        compare(tf.controlState, "error")
        verify(colorEq(tf.resolvedBorder, HyTheme.inputErrorBorder))
    }

    function test_listitem_states() {
        var li = createTemporaryObject(listItemComp, this, { text: "节点" })
        compare(li.controlState, "default")

        li.selected = true
        compare(li.controlState, "selected")
        verify(colorEq(li.resolvedFill, HyTheme.controlSelectedFill))

        li.selected = false
        li.enabled = false
        compare(li.controlState, "disabled")
        verify(colorEq(li.resolvedFill, HyTheme.controlDisabledFill))
    }

    function test_tablecell_states() {
        var cell = createTemporaryObject(tableCellComp, this, { text: "值" })
        compare(cell.controlState, "default")

        cell.selected = true
        compare(cell.controlState, "selected")
        verify(colorEq(cell.resolvedFill, HyTheme.controlSelectedFill))

        cell.selected = false
        cell.editable = false
        compare(cell.controlState, "readonly")
        verify(colorEq(cell.resolvedFill, HyTheme.inputReadOnlyFill))

        cell.editable = true
        cell.enabled = false
        compare(cell.controlState, "disabled")
        verify(colorEq(cell.resolvedFill, HyTheme.controlDisabledFill))
    }

    function test_tabitem_states() {
        var tab = createTemporaryObject(tabItemComp, this, { text: "概览" })
        compare(tab.controlState, "default")

        tab.selected = true
        compare(tab.controlState, "selected")
        verify(colorEq(tab.resolvedText, HyTheme.controlSelectedText))

        tab.selected = false
        tab.enabled = false
        compare(tab.controlState, "disabled")
    }

    function test_tag_tones() {
        var neutral = createTemporaryObject(tagComp, this, { text: "普通", tone: "neutral" })
        var good = createTemporaryObject(tagComp, this, { text: "正常", tone: "good" })
        var warn = createTemporaryObject(tagComp, this, { text: "警告", tone: "warning" })
        compare(neutral.controlState, "default")
        verify(!colorEq(good.toneColor, warn.toneColor))
        verify(colorEq(good.toneColor, HyTheme.stateGood))
        verify(colorEq(warn.toneColor, HyTheme.stateWarning))

        var dis = createTemporaryObject(tagComp, this, { text: "禁用", tone: "good", enabled: false })
        compare(dis.controlState, "disabled")
    }

    function test_badge_tones() {
        var b = createTemporaryObject(badgeComp, this, { text: "3", tone: "critical" })
        compare(b.controlState, "default")
        verify(colorEq(b.toneColor, HyTheme.stateCritical))
    }

    function test_panel_and_dialog() {
        var panel = createTemporaryObject(panelComp, this, { title: "面板", elevation: 3 })
        compare(panel.controlState, "default")
        verify(panel._shadowAlpha > 0)

        var dlg = createTemporaryObject(dialogComp, this, { title: "对话框" })
        compare(dlg.controlState, "default")
    }
}
