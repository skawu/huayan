.pragma library

// 画布纯几何算法：无工程状态、无 UI 依赖。由 HyCanvasPanel 调用，
// 使"怎么算坐标"与"谁持有 canvasWidgets/撤销栈"分离（MVVM：纯函数不持有状态）。

// 端口是组态连接语义的一部分：in = 入口，out = 出口；管段两端分别映射为 in/out。
// 不按图元名称猜端口；这里只定义默认几何落点，工程事实仍由 item.connections 持有。
// 中性工艺本体的源视框为 260×160；下列坐标是 SVG 图形管口中心的视觉锚点，
// 不是工程语义 port ID，也不新增连接持久化字段。
// 键必须与正式 catalog 的 assetId 完全一致（dotted），不是文件名 hyphen 形式。
var devicePortAnchors = {
    "component.industrial.pump": { in: [6, 78], out: [81, 9] },
    "component.industrial.tank": { in: [6, 59], out: [255, 136] },
    "component.industrial.valve": { in: [3, 80], out: [243, 80] }
}

function devicePortPoint(box, p) {
    const scale = Math.min(box.w / 260, box.h / 160)
    return { x: box.x + (box.w - 260 * scale) / 2 + p[0] * scale,
             y: box.y + (box.h - 160 * scale) / 2 + p[1] * scale }
}

// 三个工艺 Preview 的图形区在卡片左侧 44%、卡片内边距 10、源视框比例 260:160。
// 连接线贴图形本体而不是整张信息卡的外框，避免接到文字区。
function deviceGraphicBox(widget, kind) {
    const w = widget || {}
    const h = w.h || 0
    // PumpPreview 在矮卡片（h<120）用 6px 内边距，其余 Preview 与常规高度为 10px。
    const margin = (kind === "component.industrial.pump" && h > 0 && h < 120) ? 6 : 10
    const innerW = Math.max(0, (w.w || 0) - 2 * margin)
    const innerH = Math.max(0, h - 2 * margin)
    const gw = Math.max(48, Math.min(innerW * 0.44, innerH * 1.625))
    const gh = gw / 1.625
    return { x: (w.x || 0) + margin, y: (w.y || 0) + margin + (innerH - gh) / 2, w: gw, h: gh }
}

function portPoint(widget, port) {
    const w = widget || {}
    const x = w.x || 0, y = w.y || 0
    const ww = w.w || 0, hh = w.h || 0
    const name = String(port || "")
    const kind = String(w.assetId || w.componentType || "")
    const anchor = devicePortAnchors[kind]
    if (anchor && (name === "in" || name === "left" || name === "out" || name === "right")) {
        const p = (name === "in" || name === "left") ? anchor.in : anchor.out
        return devicePortPoint(deviceGraphicBox(w, kind), p)
    }
    if (name === "in" || name === "left") return { x: x, y: y + hh / 2 }
    if (name === "out" || name === "right") return { x: x + ww, y: y + hh / 2 }
    if (name === "top") return { x: x + ww / 2, y: y }
    if (name === "bottom") return { x: x + ww / 2, y: y + hh }
    return { x: x + ww / 2, y: y + hh / 2 }
}

function portLabel(port) {
    const name = String(port || "")
    if (name === "in" || name === "left") return "入口"
    if (name === "out" || name === "right") return "出口"
    if (name === "top") return "上端"
    if (name === "bottom") return "下端"
    return "连接点"
}

function alignPositions(widgets, indexes, mode, pageW, pageH) {
    const out = []
    const multi = indexes.length > 1
    const pw = pageW || 1920, ph = pageH || 1080
    let minX = Infinity, maxX = -Infinity, minY = Infinity, maxY = -Infinity
    for (let k = 0; k < indexes.length; ++k) {
        const w = widgets[indexes[k]] || {}
        minX = Math.min(minX, w.x || 0)
        maxX = Math.max(maxX, (w.x || 0) + (w.w || 0))
        minY = Math.min(minY, w.y || 0)
        maxY = Math.max(maxY, (w.y || 0) + (w.h || 0))
    }
    for (let k = 0; k < indexes.length; ++k) {
        const i = indexes[k]
        const w = widgets[i] || {}
        const cw = w.w || 0, ch = w.h || 0
        let nx = w.x || 0, ny = w.y || 0
        if (mode === "left") nx = multi ? minX : 0
        else if (mode === "right") nx = multi ? (maxX - cw) : (pw - cw)
        else if (mode === "hcenter") nx = multi ? Math.round((minX + maxX) / 2 - cw / 2) : Math.round((pw - cw) / 2)
        else if (mode === "top") ny = multi ? minY : 0
        else if (mode === "bottom") ny = multi ? (maxY - ch) : (ph - ch)
        else if (mode === "vcenter") ny = multi ? Math.round((minY + maxY) / 2 - ch / 2) : Math.round((ph - ch) / 2)
        out.push({ index: i, x: Math.round(nx), y: Math.round(ny) })
    }
    return out
}

function distributePositions(widgets, indexes, axis) {
    const out = []
    if (indexes.length < 3) return out
    const key = axis === "h" ? "x" : "y"
    const sizeKey = axis === "h" ? "w" : "h"
    const sorted = indexes.slice().sort(function (a, b) {
        return ((widgets[a] || {})[key] || 0) - ((widgets[b] || {})[key] || 0)
    })
    const first = widgets[sorted[0]] || {}, last = widgets[sorted[sorted.length - 1]] || {}
    const spanStart = (first[key] || 0) + (first[sizeKey] || 0)
    const spanEnd = last[key] || 0
    let innerSize = 0
    for (let k = 1; k < sorted.length - 1; ++k)
        innerSize += ((widgets[sorted[k]] || {})[sizeKey] || 0)
    const gap = (spanEnd - spanStart - innerSize) / (sorted.length - 1)
    let cursor = spanStart + gap
    for (let k = 1; k < sorted.length - 1; ++k) {
        out.push({ index: sorted[k], key: key, value: Math.round(cursor) })
        cursor += ((widgets[sorted[k]] || {})[sizeKey] || 0) + gap
    }
    return out
}

function snapPosition(widgets, selfIndex, x, y, w, h, threshold, grid, pageW, pageH) {
    const vTargets = [(pageW || 0) / 2], hTargets = [(pageH || 0) / 2]
    for (let i = 0; i < widgets.length; ++i) {
        if (i === selfIndex) continue
        const o = widgets[i] || {}
        const ow = o.w || 0, oh = o.h || 0
        vTargets.push(o.x || 0, (o.x || 0) + ow / 2, (o.x || 0) + ow)
        hTargets.push(o.y || 0, (o.y || 0) + oh / 2, (o.y || 0) + oh)
    }
    const dv = [x, x + w / 2, x + w], dh = [y, y + h / 2, y + h]
    let bestV = null, bestVd = threshold
    for (let a = 0; a < dv.length; ++a) for (let t = 0; t < vTargets.length; ++t) {
        const d = Math.abs(dv[a] - vTargets[t]); if (d <= bestVd) { bestVd = d; bestV = vTargets[t] }
    }
    let bestH = null, bestHd = threshold
    for (let a = 0; a < dh.length; ++a) for (let t = 0; t < hTargets.length; ++t) {
        const d = Math.abs(dh[a] - hTargets[t]); if (d <= bestHd) { bestHd = d; bestH = hTargets[t] }
    }
    let gx = x, gy = y
    const guides = []
    if (bestV !== null) {
        let anchor = dv[0]
        for (let a = 1; a < dv.length; ++a) if (Math.abs(dv[a] - bestV) < Math.abs(anchor - bestV)) anchor = dv[a]
        gx = x + (bestV - anchor)
        guides.push({ orient: "v", pos: bestV })
    } else gx = Math.round(gx / (grid || 1)) * (grid || 1)
    if (bestH !== null) {
        let anchor = dh[0]
        for (let a = 1; a < dh.length; ++a) if (Math.abs(dh[a] - bestH) < Math.abs(anchor - bestH)) anchor = dh[a]
        gy = y + (bestH - anchor)
        guides.push({ orient: "h", pos: bestH })
    } else gy = Math.round(gy / (grid || 1)) * (grid || 1)
    return { x: gx, y: gy, guides: guides }
}
