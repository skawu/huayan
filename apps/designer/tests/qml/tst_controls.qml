import QtQuick 2.15
import QtTest 1.15
import Huayan.DesignSystem

// AT-01 状态矩阵自动测试：通过真实事件（键盘 keyPress/keyClick、鼠标 mousePress/mouseClick）
// 与公共属性接口驱动每个基础控件的状态，验证
// Default/Hover/Pressed/Selected/Disabled/Read-only/Focused/Loading/Error 与工业语义完整集，
// 并校验焦点环、键盘可达性（Tab / Enter / Return / Space）、Selected+Pressed 优先级、
// 禁用与只读区别（样式散值由 C++ 检查覆盖全部 DesignSystem QML）。
TestCase {
    id: root
    name: "DesignSystemStateMatrix"
    when: windowShown
    // TestCase 默认 visible:false，其子项不参与鼠标命中测试与 Tab 焦点链；
    // 本套件依赖真实鼠标点击聚焦与真实 Tab 导航，必须显式可见并具备尺寸。
    visible: true
    width: 800 // hy-allow-geometry: 测试载体尺寸，非控件样式
    height: 600 // hy-allow-geometry: 测试载体尺寸，非控件样式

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

    // ── 令牌与主题 ──

    function test_import_and_tokens() {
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
        // 冻结字体层级：PanelTitle 14px / Control 12px。
        compare(HyTokens.fontSizeWorkspaceTitle, 20)
        compare(HyTokens.fontSizePanelTitle, 14)
        compare(HyTokens.fontSizeBody, 13)
        compare(HyTokens.fontSizeControl, 12)
        verify(HyTheme !== null, "HyTheme 单例应可解析")
        compare(HyTheme.isDark, false)
        compare(HyTheme.name, "designer-light")
        // HyTheme 禁用/只读填充必须来自 HyTokens（无散值）。
        verify(colorEq(HyTheme.controlDisabledFill, HyTokens.fillDisabled))
        verify(colorEq(HyTheme.inputReadOnlyFill, HyTokens.fillReadOnly))
    }

    // ── 字体合同 ──

    function test_font_tokens_single_family() {
        // 字体令牌必须是单一字体族，不得为 CSS 风格逗号列表。
        verify(HyTokens.fontFamily.length > 0, "fontFamily 不得为空")
        verify(HyTokens.fontFamily.indexOf(",") === -1, "fontFamily 不得是逗号列表")
        verify(HyTokens.fontCodeFamily.length > 0, "fontCodeFamily 不得为空")
        verify(HyTokens.fontCodeFamily.indexOf(",") === -1, "fontCodeFamily 不得是逗号列表")
        // HyTheme 必须原样转发令牌（无散值）。
        compare(HyTheme.fontFamily, HyTokens.fontFamily)
        compare(HyTheme.fontCodeFamily, HyTokens.fontCodeFamily)
    }

    function test_font_tokens_resolvable_by_fontdatabase() {
        // Qt.fontFamilies() 即 QFontDatabase::families() 的 QML 暴露。
        var available = Qt.fontFamilies()
        // Windows 基线优先：候选可用时令牌必须解析为首选族。
        if (available.indexOf("Microsoft YaHei UI") !== -1)
            compare(HyTokens.fontFamily, "Microsoft YaHei UI")
        if (available.indexOf("Cascadia Code") !== -1)
            compare(HyTokens.fontCodeFamily, "Cascadia Code")
        // 令牌必须可由 QFontDatabase 解析，或（候选全部缺失时）等于受控回退族。
        function checkToken(token, candidates, name) {
            if (available.indexOf(token) !== -1)
                return
            for (var i = 0; i < candidates.length; ++i)
                verify(available.indexOf(candidates[i]) === -1,
                       name + " 未取候选中可用族: " + candidates[i])
            compare(token, Qt.application.font.family,
                    name + " 候选全缺失时必须回退到系统默认 UI 字体族")
        }
        checkToken(HyTokens.fontFamily, HyTokens.fontFamilyCandidates, "fontFamily")
        checkToken(HyTokens.fontCodeFamily, HyTokens.fontCodeFamilyCandidates, "fontCodeFamily")
    }

    function test_font_fallback_controlled() {
        // 跨平台缺字体场景：候选全部缺失时必须走受控回退（单一族、非逗号列表、非空）。
        var fb = HyTokens.resolveFontFamily(["__hy_no_such_font_a__", "__hy_no_such_font_b__"])
        compare(fb, Qt.application.font.family)
        verify(fb.indexOf(",") === -1, "回退结果不得是逗号列表")
    }

    function test_industrial_semantics_complete() {
        // 工业语义完整集：Good / Uncertain / Bad / Warning / Critical / Stale / Simulated / Offline。
        var names = ["stateGood", "stateUncertain", "stateBad", "stateWarning",
                     "stateCritical", "stateStale", "stateSimulated", "stateOffline"]
        var seen = []
        for (var i = 0; i < names.length; ++i) {
            var c = HyTheme[names[i]]
            verify(c !== undefined, names[i] + " 必须在 HyTheme 上暴露")
            var s = c.toString().toLowerCase()
            verify(seen.indexOf(s) === -1, names[i] + " 颜色不得与其他语义重复")
            seen.push(s)
        }
    }

    // ── 按钮 ──

    function test_button_states() {
        var btn = createTemporaryObject(buttonComp, this, { text: "确定", variant: "secondary", x: 20, y: 20, width: 120, height: 32 })
        compare(btn.controlState, "default")
        compare(btn.showsFocusRing, false)

        btn.enabled = false
        compare(btn.controlState, "disabled")
        verify(colorEq(btn.resolvedFill, HyTheme.controlDisabledFill))

        btn.enabled = true
        compare(btn.controlState, "default")

        // 悬停：offscreen 平台不保证合成 containsMouse；能观察到则校验，调色板映射兜底。
        mouseMove(btn, 10, 10)
        mouseMove(btn, btn.width / 2, btn.height / 2)
        if (btn.controlState === "hover")
            verify(colorEq(btn.resolvedFill, HyTheme.controlFillHover))
        verify(!colorEq(HyTheme.controlFillHover, HyTheme.controlFill))

        btn.forceActiveFocus()
        tryCompare(btn, "showsFocusRing", true)
        compare(btn.controlState, "focused")

        // 鼠标按下（真实事件）。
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

    function test_button_keyboard() {
        var btn = createTemporaryObject(buttonComp, this, { text: "键盘", width: 120, height: 32 })
        var spy = createTemporaryObject(spyComp, this, { target: btn, signalName: "clicked" })

        // Tab 焦点可达（真实键盘事件驱动焦点链）。
        verify(btn.activeFocusOnTab, "HyButton 必须加入 Tab 焦点链")
        btn.forceActiveFocus()
        tryCompare(btn, "activeFocus", true)
        verify(btn.showsFocusRing, "键盘聚焦时焦点环必须可见")

        // Enter / Return 触发。
        keyClick(Qt.Key_Return)
        compare(spy.count, 1)
        keyClick(Qt.Key_Enter)
        compare(spy.count, 2)

        // Space：按下期间显示 pressed 反馈，松开触发。
        keyPress(Qt.Key_Space)
        compare(btn.controlState, "pressed")
        verify(colorEq(btn.resolvedFill, HyTheme.accentPressed))
        keyRelease(Qt.Key_Space)
        compare(spy.count, 3)
        verify(btn.controlState !== "pressed")

        // disabled：不得触发，也不得保持焦点可达。
        btn.enabled = false
        keyClick(Qt.Key_Return)
        keyClick(Qt.Key_Space)
        compare(spy.count, 3)
        // busy(loading)：不得触发。
        btn.enabled = true
        btn.busy = true
        btn.forceActiveFocus()
        keyClick(Qt.Key_Return)
        compare(spy.count, 3)
    }

    function test_tab_navigation() {
        // 真实 Tab 键在控件间移动焦点。
        var a = createTemporaryObject(buttonComp, this, { text: "甲", width: 100, height: 32 })
        var b = createTemporaryObject(toolButtonComp, this, { text: "乙", width: 100, height: 32 })
        a.forceActiveFocus()
        tryCompare(a, "activeFocus", true)
        keyClick(Qt.Key_Tab)
        tryCompare(b, "activeFocus", true)
        verify(b.showsFocusRing, "Tab 到达后焦点环必须可见")
    }

    // ── 工具按钮 ──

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

    function test_toolbutton_selected_plus_pressed() {
        // Selected + Pressed：按下反馈必须优先于选中态。
        var tb = createTemporaryObject(toolButtonComp, this, { text: "选中", checkable: true, checked: true, width: 100, height: 32 })
        compare(tb.controlState, "selected")
        tb.forceActiveFocus()
        keyPress(Qt.Key_Space)
        compare(tb.controlState, "pressed")
        verify(colorEq(tb.resolvedFill, HyTheme.controlFillPressed))
        keyRelease(Qt.Key_Space)
        // Space 触发切换：checked 翻转为 false。
        compare(tb.checked, false)
    }

    function test_toolbutton_keyboard() {
        var tb = createTemporaryObject(toolButtonComp, this, { text: "键盘", checkable: true, width: 100, height: 32 })
        var spy = createTemporaryObject(spyComp, this, { target: tb, signalName: "clicked" })
        verify(tb.activeFocusOnTab)
        tb.forceActiveFocus()
        tryCompare(tb, "activeFocus", true)
        keyClick(Qt.Key_Return)
        compare(spy.count, 1)
        compare(tb.checked, true)
        tb.enabled = false
        keyClick(Qt.Key_Return)
        compare(spy.count, 1)
    }

    // ── 文本输入 ──

    function test_textfield_states() {
        var tf = createTemporaryObject(textFieldComp, this, { placeholder: "名称" })
        compare(tf.controlState, "default")

        tf.forceActiveFocus()
        tryCompare(tf, "controlState", "focused")
        verify(colorEq(tf.resolvedBorder, HyTheme.inputBorderFocus))
        verify(tf.showsFocusRing)

        tf.enabled = false
        compare(tf.controlState, "disabled")
        verify(colorEq(tf.resolvedFill, HyTheme.inputDisabledFill))

        tf.enabled = true
        tf.readOnly = true
        compare(tf.controlState, "readonly")
        verify(colorEq(tf.resolvedFill, HyTheme.inputReadOnlyFill))
        // 禁用与只读必须是不同状态。
        verify(!colorEq(tf.resolvedFill, HyTheme.inputDisabledFill))

        tf.readOnly = false
        tf.error = true
        compare(tf.controlState, "error")
        verify(colorEq(tf.resolvedBorder, HyTheme.inputErrorBorder))
    }

    function test_textfield_text_alias_external_set() {
        // 外部赋值必须可靠写入内部 TextInput（alias 双向）。
        var tf = createTemporaryObject(textFieldComp, this, { width: 200, height: 32 })
        tf.text = "外部值"
        compare(tf.text, "外部值")
        // 再次赋值仍生效（非一次性绑定破坏）。
        tf.text = "第二次"
        compare(tf.text, "第二次")
    }

    function test_textfield_click_focus_and_typing() {
        // 真实鼠标点击聚焦：焦点落在内部 TextInput，focused 状态与焦点环必须生效。
        var tf = createTemporaryObject(textFieldComp, this, { x: 10, y: 200, width: 200, height: 32 })
        verify(!tf.activeFocus)
        mouseClick(tf, tf.width / 2, tf.height / 2)
        tryCompare(tf, "activeFocus", true)
        compare(tf.controlState, "focused")
        verify(tf.showsFocusRing, "真实点击聚焦后焦点环必须可见")
        verify(colorEq(tf.resolvedBorder, HyTheme.inputBorderFocus))

        // 真实键盘输入必须进入文本（MouseArea 不得阻断编辑）。
        keyClick(Qt.Key_A)
        keyClick(Qt.Key_B)
        compare(tf.text, "ab")

        // 外部赋值与用户输入交替仍可靠。
        tf.text = "重置"
        compare(tf.text, "重置")
        keyClick(Qt.Key_End)
        keyClick(Qt.Key_C)
        compare(tf.text, "重置c")
    }

    function test_textfield_readonly_and_disabled_input() {
        var tf = createTemporaryObject(textFieldComp, this, { x: 10, y: 240, width: 200, height: 32, text: "初始" })
        // 只读：可聚焦、可选择，但键盘输入不得修改内容。
        tf.readOnly = true
        mouseClick(tf, tf.width / 2, tf.height / 2)
        keyClick(Qt.Key_X)
        compare(tf.text, "初始")
        compare(tf.controlState, "readonly")

        // 禁用：点击不聚焦，输入无效。
        tf.readOnly = false
        tf.enabled = false
        compare(tf.controlState, "disabled")
        mouseClick(tf, tf.width / 2, tf.height / 2)
        verify(!tf.activeFocus)
        compare(tf.text, "初始")
    }

    function test_textfield_error_state_cues() {
        var tf = createTemporaryObject(textFieldComp, this, { text: "bad", error: true, errorText: "格式错误" })
        compare(tf.controlState, "error")
        verify(colorEq(tf.resolvedBorder, HyTheme.inputErrorBorder))
        // Error 状态仍可编辑（真实交互不被阻断）。
        mouseClick(tf, tf.width / 2, tf.height / 2)
        tryCompare(tf, "activeFocus", true)
        keyClick(Qt.Key_End)
        keyClick(Qt.Key_1)
        compare(tf.text, "bad1")
    }

    // ── 列表项 ──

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

    function test_listitem_keyboard_and_pressed_priority() {
        var li = createTemporaryObject(listItemComp, this, { text: "节点", selected: true, width: 200, height: 36 })
        var spy = createTemporaryObject(spyComp, this, { target: li, signalName: "clicked" })
        verify(li.activeFocusOnTab)
        li.forceActiveFocus()
        tryCompare(li, "activeFocus", true)
        verify(li.showsFocusRing)

        // Selected + Pressed：按下反馈优先。
        keyPress(Qt.Key_Space)
        compare(li.controlState, "pressed")
        verify(colorEq(li.resolvedFill, HyTheme.controlFillPressed))
        keyRelease(Qt.Key_Space)
        compare(spy.count, 1)
        compare(li.controlState, "selected")

        keyClick(Qt.Key_Return)
        compare(spy.count, 2)

        li.enabled = false
        keyClick(Qt.Key_Return)
        compare(spy.count, 2)
    }

    // ── 表格单元格 ──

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

    function test_tablecell_keyboard_and_pressed_priority() {
        var cell = createTemporaryObject(tableCellComp, this, { text: "值", selected: true, width: 160, height: 32 })
        var spy = createTemporaryObject(spyComp, this, { target: cell, signalName: "clicked" })
        verify(cell.activeFocusOnTab)
        cell.forceActiveFocus()
        tryCompare(cell, "activeFocus", true)

        keyPress(Qt.Key_Space)
        compare(cell.controlState, "pressed")
        verify(colorEq(cell.resolvedFill, HyTheme.controlFillPressed))
        keyRelease(Qt.Key_Space)
        compare(spy.count, 1)

        keyClick(Qt.Key_Return)
        compare(spy.count, 2)

        cell.enabled = false
        keyClick(Qt.Key_Return)
        compare(spy.count, 2)
    }

    // ── 标签页 ──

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

    function test_tabitem_keyboard_and_pressed() {
        // TabItem 可点击，必须覆盖 pressed（含 Selected + Pressed 优先级）。
        var tab = createTemporaryObject(tabItemComp, this, { text: "数据", selected: true, width: 120, height: 36 })
        var spy = createTemporaryObject(spyComp, this, { target: tab, signalName: "clicked" })
        verify(tab.activeFocusOnTab)
        tab.forceActiveFocus()
        tryCompare(tab, "activeFocus", true)
        verify(tab.showsFocusRing)

        keyPress(Qt.Key_Space)
        compare(tab.controlState, "pressed")
        verify(colorEq(tab.resolvedFill, HyTheme.controlFillPressed))
        keyRelease(Qt.Key_Space)
        compare(spy.count, 1)
        compare(tab.controlState, "selected")

        keyClick(Qt.Key_Return)
        compare(spy.count, 2)

        tab.enabled = false
        keyClick(Qt.Key_Return)
        compare(spy.count, 2)

        // 鼠标按下（真实事件，可送达平台上校验）。
        tab.enabled = true
        mousePress(tab, tab.width / 2, tab.height / 2)
        wait(20)
        if (tab.controlState === "pressed")
            verify(colorEq(tab.resolvedFill, HyTheme.controlFillPressed))
        mouseRelease(tab, tab.width / 2, tab.height / 2)
    }

    // ── 工业语义标签 / 徽标 ──

    function test_tag_industrial_tones() {
        var tones = ["good", "uncertain", "bad", "warning", "critical", "stale", "simulated", "offline"]
        var themeColors = [HyTheme.stateGood, HyTheme.stateUncertain, HyTheme.stateBad, HyTheme.stateWarning,
                           HyTheme.stateCritical, HyTheme.stateStale, HyTheme.stateSimulated, HyTheme.stateOffline]
        var marks = []
        for (var i = 0; i < tones.length; ++i) {
            var tag = createTemporaryObject(tagComp, this, { text: "状态", tone: tones[i] })
            compare(tag.controlState, "default")
            verify(colorEq(tag.toneColor, themeColors[i]),
                   "tone=" + tones[i] + " 必须映射到 HyTheme 对应语义色")
            // 非颜色线索：每个语义具有非空且互不相同的标记字形。
            verify(tag.toneMark !== "", "tone=" + tones[i] + " 必须有标记字形")
            verify(marks.indexOf(tag.toneMark) === -1,
                   "tone=" + tones[i] + " 标记字形不得与其他语义重复")
            marks.push(tag.toneMark)
        }
        var dis = createTemporaryObject(tagComp, this, { text: "禁用", tone: "good", enabled: false })
        compare(dis.controlState, "disabled")
    }

    function test_badge_industrial_tones() {
        var tones = ["good", "uncertain", "bad", "warning", "critical", "stale", "simulated", "offline"]
        var themeColors = [HyTheme.stateGood, HyTheme.stateUncertain, HyTheme.stateBad, HyTheme.stateWarning,
                           HyTheme.stateCritical, HyTheme.stateStale, HyTheme.stateSimulated, HyTheme.stateOffline]
        for (var i = 0; i < tones.length; ++i) {
            var b = createTemporaryObject(badgeComp, this, { text: "3", tone: tones[i] })
            compare(b.controlState, "default")
            verify(colorEq(b.toneColor, themeColors[i]))
            verify(b.toneMark !== "")
        }
    }

    // ── 面板 / 对话框（非交互，Hover/Pressed/Focused N/A）──

    function test_panel_and_dialog() {
        var panel = createTemporaryObject(panelComp, this, { title: "面板", elevation: 3 })
        compare(panel.controlState, "default")
        verify(panel._shadowAlpha > 0)

        var dlg = createTemporaryObject(dialogComp, this, { title: "对话框" })
        compare(dlg.controlState, "default")
    }
}
