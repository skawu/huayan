.pragma library

// T6-1 第七刀：窗口业务逻辑/状态编排函数从 HyDesignerWindow.qml 主壳下沉。
// 主壳仅保留属性声明、布局组装与信号接线；窗口级函数经 Logic.init 注入窗口实例(_win)
// 与模块依赖(_Metadata/_Catalogs/_Presets/_ProjectIO)，模块保持无状态、零调用点改动。
// 每个函数体以 with(_win){...} 包裹，窗口属性/方法访问保持原样，仅依赖外部模块处显式加 _ 前缀。

var _win = null
var _Metadata = null
var _Catalogs = null
var _Presets = null
var _ProjectIO = null
var _widgetFactory = null
var _mqtt = null
var _automation = null

function init(win, metadata, catalogs, presets, projectIO, _widgetFactory, mqtt, automation) {
    _win = win
    _Metadata = metadata
    _Catalogs = catalogs
    _Presets = presets
    _ProjectIO = projectIO
    _widgetFactory = _widgetFactory
    _mqtt = mqtt
    _automation = automation
}

function resolveComponentMetadata(kind) {
    with (_win) {
        if (!kind || kind.length === 0) return null
        if (componentMetadataMap[kind] !== undefined) return componentMetadataMap[kind]
        var meta = projectDocumentControllerRef.componentMetadataFor(kind)
        if (meta && Object.keys(meta).length > 0) {
            componentMetadataMap[kind] = meta
            return meta
        }
        componentMetadataMap[kind] = null
        return null
        }
}

function hasRuntimeEntry(kind) {
    with (_win) {
        var meta = resolveComponentMetadata(kind)
        return meta && meta.runtimeEntry && String(meta.runtimeEntry).length > 0
        }
}

function slugify(text) {
    with (_win) {
        return _Metadata.slugify(text)
        }
}

function assetRelativePath(fileName) {
    with (_win) {
        return _Metadata.assetRelativePath(fileName)
        }
}

function assetUrl(fileName) {
    with (_win) {
        return Qt.resolvedUrl(_Metadata.assetRelativePath(fileName))
        }
}

function kindUsesWidgetFactory(kind) {
    with (_win) {
        return widgetFactoryKinds.indexOf(kind) >= 0
        }
}

function kindDefaultIconFile(kind) {
    with (_win) {
        return _Metadata.kindDefaultIconFile(kind)
        }
}

function kindDefaultSize(kind) {
    with (_win) {
        return _Metadata.kindDefaultSize(kind)
        }
}

// #1177 阶段 B 候选 B：模板单一真理源——优先 C++ 规范目录 assetCatalog().templates
// （与新建工程对话框 HyNewProjectDialog 一致），缺失/为空回退静态 _Catalogs.templateCatalog()。
// chips（rebuildTemplateModel）与标题/按钮（templateMeta/templateLabel）都走此口径，保证一致。
function designerTemplateEntries() {
    var cat = (typeof projectDocumentControllerRef !== "undefined" && projectDocumentControllerRef && projectDocumentControllerRef.assetCatalog)
        ? projectDocumentControllerRef.assetCatalog() : null
    if (cat && cat.templates && cat.templates.length > 0)
        return cat.templates
    return _Catalogs.templateCatalog()
}

// 规范为 projectNew 面板字段：委托 required key/shortLabel；标题/按钮读 label/description；
// makeDefaultPage 读 key/background。C++ 目录模板无 shortLabel/background，这里补齐默认。
function normalizeDesignerTemplate(src, index) {
    src = src || {}
    var label = src.label || src.name || src.id || "模板"
    return {
        key: src.key || src.templateType || src.id || ("template-" + index),
        label: label,
        shortLabel: src.shortLabel || label,
        description: src.description || "",
        background: src.background || "#08131f"
    }
}

function templateMeta(templateKey) {
    with (_win) {
        var entries = designerTemplateEntries()
        for (var i = 0; i < entries.length; ++i) {
            var entry = normalizeDesignerTemplate(entries[i], i)
            if (entry.key === templateKey)
                return entry
        }
        // 未命中目录（如既有工程使用的静态键 overview/detail/video/process）→ 回退静态清单，避免破坏既有页面
        return _Metadata.templateMeta(templateKey)
        }
}

function templateLabel(templateKey) {
    with (_win) {
        return templateMeta(templateKey).label
        }
}

function assetAccent(assetCategory) {
    with (_win) {
        return _Metadata.assetAccent(assetCategory)
        }
}

function isOverviewP0LibraryCategory(categoryName) {
    with (_win) {
        return _Metadata.isOverviewP0LibraryCategory(categoryName)
        }
}

function isVideoP0LibraryCategory(categoryName) {
    with (_win) {
        return _Metadata.isVideoP0LibraryCategory(categoryName)
        }
}

function isProcessP0LibraryCategory(categoryName) {
    with (_win) {
        return _Metadata.isProcessP0LibraryCategory(categoryName)
        }
}

function isOverviewP0AssetCategory(categoryName) {
    with (_win) {
        return _Metadata.isOverviewP0AssetCategory(categoryName)
        }
}

function isProcessP0AssetCategory(categoryName) {
    with (_win) {
        return _Metadata.isProcessP0AssetCategory(categoryName)
        }
}

function isVideoP0AssetCategory(categoryName) {
    with (_win) {
        return _Metadata.isVideoP0AssetCategory(categoryName)
        }
}

function isMetadataDrivenKind(kind) {
    with (_win) {
        return _Metadata.isMetadataDrivenKind(kind)
        }
}

function normalizeMetadataCategory(categoryName) {
    with (_win) {
        return _Metadata.normalizeMetadataCategory(categoryName)
        }
}

function metadataFill(categoryName) {
    with (_win) {
        return _Metadata.metadataFill(categoryName)
        }
}

function metadataDetail(entry) {
    with (_win) {
        return _Metadata.metadataDetail(entry)
        }
}

function metadataLibraryEntries() {
    with (_win) {
        var entries = []
        for (var i = 0; i < componentMetadataCatalog.length; ++i) {
            var entry = componentMetadataCatalog[i]
            entries.push({
                category: normalizeMetadataCategory(entry.category || "Metadata"),
                kind: entry.type,
                label: entry.title,
                fill: metadataFill(entry.category || ""),
                detail: metadataDetail(entry),
                sourceType: "designer-metadata"
            })
        }
        return entries
        }
}

function makeDefaultPage(index, templateKey) {
    with (_win) {
        var meta = templateMeta(templateKey || "overview")
        return {
            "id": "page-" + (index + 1),
            "title": meta.shortLabel + " " + (index + 1),
            "width": 1920,
            "height": 1080,
            "templateType": meta.key,
            "background": { "color": meta.background },
            "items": []
        }
        }
}

function rebuildTemplateModel() {
    with (_win) {
        templateModel.clear()
        var entries = designerTemplateEntries()
        for (var i = 0; i < entries.length; ++i) {
            templateModel.append(normalizeDesignerTemplate(entries[i], i))
        }
        }
}

function rebuildLibraryModel() {
    with (_win) {
        libraryModel.clear()
        var orderedCatalog = []
        var metadataEntries = metadataLibraryEntries()
        for (var metadataIndex = 0; metadataIndex < metadataEntries.length; ++metadataIndex) {
            orderedCatalog.push(metadataEntries[metadataIndex])
        }
        for (var catalogIndex = 0; catalogIndex < _Catalogs.libraryCatalog().length; ++catalogIndex) {
            var catalogEntry = _Catalogs.libraryCatalog()[catalogIndex]
            if (!isMetadataDrivenKind(catalogEntry.kind)) {
                orderedCatalog.push(catalogEntry)
            }
        }
        if (currentPageTemplateKey === "overview-p0") {
            orderedCatalog.sort(function(leftEntry, rightEntry) {
                var leftPriority = leftEntry.category === "P0 Overview Presets" ? -1 : (isOverviewP0LibraryCategory(leftEntry.category) ? 0 : 1)
                var rightPriority = rightEntry.category === "P0 Overview Presets" ? -1 : (isOverviewP0LibraryCategory(rightEntry.category) ? 0 : 1)
                if (leftPriority !== rightPriority) {
                    return leftPriority - rightPriority
                }
                return 0
            })
        } else if (currentPageTemplateKey === "process-p0") {
            orderedCatalog.sort(function(leftEntry, rightEntry) {
                var leftPriority = leftEntry.category === "P0 Presets" ? -1 : (isProcessP0LibraryCategory(leftEntry.category) ? 0 : 1)
                var rightPriority = rightEntry.category === "P0 Presets" ? -1 : (isProcessP0LibraryCategory(rightEntry.category) ? 0 : 1)
                if (leftPriority !== rightPriority) {
                    return leftPriority - rightPriority
                }
                return 0
            })
        } else if (currentPageTemplateKey === "video-p0") {
            orderedCatalog.sort(function(leftEntry, rightEntry) {
                var leftPriority = leftEntry.category === "P0 Video Presets" ? -1 : (isVideoP0LibraryCategory(leftEntry.category) ? 0 : 1)
                var rightPriority = rightEntry.category === "P0 Video Presets" ? -1 : (isVideoP0LibraryCategory(rightEntry.category) ? 0 : 1)
                if (leftPriority !== rightPriority) {
                    return leftPriority - rightPriority
                }
                return 0
            })
        }
        for (var i = 0; i < orderedCatalog.length; ++i) {
            var entry = Object.assign({ assetFile: "" }, orderedCatalog[i])
            libraryModel.append(entry)
        }
        var orderedAssets = _Catalogs.assetCatalog().slice()
        if (currentPageTemplateKey === "overview-p0") {
            orderedAssets.sort(function(leftAsset, rightAsset) {
                var leftPriority = isOverviewP0AssetCategory(leftAsset.category) ? 0 : 1
                var rightPriority = isOverviewP0AssetCategory(rightAsset.category) ? 0 : 1
                if (leftPriority !== rightPriority) {
                    return leftPriority - rightPriority
                }
                return 0
            })
        } else if (currentPageTemplateKey === "process-p0") {
            orderedAssets.sort(function(leftAsset, rightAsset) {
                var leftPriority = isProcessP0AssetCategory(leftAsset.category) ? 0 : 1
                var rightPriority = isProcessP0AssetCategory(rightAsset.category) ? 0 : 1
                if (leftPriority !== rightPriority) {
                    return leftPriority - rightPriority
                }
                return 0
            })
        } else if (currentPageTemplateKey === "video-p0") {
            orderedAssets.sort(function(leftAsset, rightAsset) {
                var leftPriority = isVideoP0AssetCategory(leftAsset.category) ? 0 : 1
                var rightPriority = isVideoP0AssetCategory(rightAsset.category) ? 0 : 1
                if (leftPriority !== rightPriority) {
                    return leftPriority - rightPriority
                }
                return 0
            })
        }
        for (var j = 0; j < orderedAssets.length; ++j) {
            var assetEntry = orderedAssets[j]
            libraryModel.append({
                category: assetEntry.category,
                kind: "AssetIcon",
                label: assetEntry.name,
                fill: assetEntry.fill,
                detail: assetEntry.detail,
                sourceType: "asset",
                assetFile: assetEntry.file
            })
        }
        if ((currentPageTemplateKey === "process-p0" || currentPageTemplateKey === "overview-p0" || currentPageTemplateKey === "video-p0") && libraryModel.count > 0) {
            var focusedEntry = libraryModel.get(0)
            selectLibraryEntry(focusedEntry.kind, focusedEntry.label, focusedEntry.fill, focusedEntry.category, focusedEntry.detail, focusedEntry.sourceType, focusedEntry.assetFile)
        }
        }
}

function rebuildAssetModel() {
    with (_win) {
        assetModel.clear()
        var orderedAssets = _Catalogs.assetCatalog().slice()
        if (currentPageTemplateKey === "overview-p0") {
            orderedAssets.sort(function(leftAsset, rightAsset) {
                var leftPriority = isOverviewP0AssetCategory(leftAsset.category) ? 0 : 1
                var rightPriority = isOverviewP0AssetCategory(rightAsset.category) ? 0 : 1
                if (leftPriority !== rightPriority) {
                    return leftPriority - rightPriority
                }
                return 0
            })
        } else if (currentPageTemplateKey === "process-p0") {
            orderedAssets.sort(function(leftAsset, rightAsset) {
                var leftPriority = isProcessP0AssetCategory(leftAsset.category) ? 0 : 1
                var rightPriority = isProcessP0AssetCategory(rightAsset.category) ? 0 : 1
                if (leftPriority !== rightPriority) {
                    return leftPriority - rightPriority
                }
                return 0
            })
        } else if (currentPageTemplateKey === "video-p0") {
            orderedAssets.sort(function(leftAsset, rightAsset) {
                var leftPriority = isVideoP0AssetCategory(leftAsset.category) ? 0 : 1
                var rightPriority = isVideoP0AssetCategory(rightAsset.category) ? 0 : 1
                if (leftPriority !== rightPriority) {
                    return leftPriority - rightPriority
                }
                return 0
            })
        }
        for (var i = 0; i < orderedAssets.length; ++i) {
            assetModel.append(orderedAssets[i])
        }
        }
}

function syncPageModel() {
    with (_win) {
        pageModel.clear()
        for (var i = 0; i < pages.length; ++i) {
            var page = pages[i]
            pageModel.append({
                "pageName": page.title || ("Page " + (i + 1)),
                "templateName": templateLabel(page.templateType || "overview")
            })
        }
        }
}

function displayPropertyName(widgetData) {
    with (_win) {
        return _Metadata.displayPropertyName(widgetData)
        }
}

function widgetDisplayLabel(widgetData, fallbackLabel) {
    with (_win) {
        return _Metadata.widgetDisplayLabel(widgetData, fallbackLabel)
        }
}

function setWidgetDisplayLabel(widgetData, label) {
    with (_win) {
        _Metadata.setWidgetDisplayLabel(widgetData, label)
        }
}

function cloneData(value) {
    with (_win) {
        return _Metadata.cloneData(value)
        }
}

function createDesignerNodeData(kind, label, fill, x, y, width, height, extraProperties) {
    with (_win) {
        var size = kindDefaultSize(kind)
        var iconFile = (extraProperties && extraProperties.assetHint) ? extraProperties.assetHint : kindDefaultIconFile(kind)
        var properties = Object.assign({
            title: label,
            fillColor: fill
        }, extraProperties || {})
        if (!properties.iconSource && iconFile.length > 0) {
            properties.iconSource = assetUrl(iconFile)
        }

        return {
            id: "widget-" + nextComponentIndex,
            type: kind,
            x: x,
            y: y,
            width: width || size.width,
            height: height || size.height,
            properties: properties,
            bindings: {},
            actions: {}
        }
        }
}

function templateStarterItems(templateKey) {
    with (_win) {
        return _Metadata.templateStarterItems(templateKey, createDesignerNodeData)
        }
}

function normalizeProjectTag(tagData, fallbackIndex) {
    with (_win) {
        var source = tagData || {}
        var tagName = source.name
        if (!tagName || tagName.length === 0) {
            tagName = "tag_" + (fallbackIndex + 1)
        }

        var dataType = source.dataType || "double"
        if (projectTagDataTypes.indexOf(dataType) < 0) {
            dataType = "double"
        }

        return {
            name: tagName,
            dataType: dataType,
            value: source.value !== undefined ? source.value : 0,
            description: source.description || "",
            isValid: source.isValid !== undefined ? !!source.isValid : true
        }
        }
}

function normalizedProjectTags(tags) {
    with (_win) {
        var normalized = []
        for (var i = 0; i < (tags || []).length; ++i) {
            normalized.push(normalizeProjectTag(tags[i], i))
        }
        return normalized
        }
}

function setProjectTags(tags) {
    with (_win) {
        projectTags = normalizedProjectTags(tags)
        if (projectTags.length === 0) {
            selectedProjectTagIndex = -1
        } else if (selectedProjectTagIndex < 0 || selectedProjectTagIndex >= projectTags.length) {
            selectedProjectTagIndex = 0
        }
        }
}

function addProjectTag() {
    with (_win) {
        var nextTags = projectTags.slice()
        nextTags.push(normalizeProjectTag({}, nextTags.length))
        projectTags = nextTags
        selectedProjectTagIndex = nextTags.length - 1
        projectDirty = true
        statusMessage = "Added project tag " + projectTags[selectedProjectTagIndex].name
        }
}

function removeSelectedProjectTag() {
    with (_win) {
        if (selectedProjectTagIndex < 0 || selectedProjectTagIndex >= projectTags.length) {
            statusMessage = "No project tag selected"
            return
        }

        var removedName = projectTags[selectedProjectTagIndex].name
        var nextTags = projectTags.slice()
        nextTags.splice(selectedProjectTagIndex, 1)
        projectTags = nextTags
        if (nextTags.length === 0) {
            selectedProjectTagIndex = -1
        } else {
            selectedProjectTagIndex = Math.min(selectedProjectTagIndex, nextTags.length - 1)
        }
        projectDirty = true
        statusMessage = "Removed project tag " + removedName
        }
}

function updateSelectedProjectTag(fieldName, fieldValue) {
    with (_win) {
        if (selectedProjectTagIndex < 0 || selectedProjectTagIndex >= projectTags.length) {
            return
        }

        var nextTags = projectTags.slice()
        var nextTag = Object.assign({}, nextTags[selectedProjectTagIndex])
        nextTag[fieldName] = fieldValue
        nextTags[selectedProjectTagIndex] = normalizeProjectTag(nextTag, selectedProjectTagIndex)
        projectTags = nextTags
        projectDirty = true
        }
}

function sidebarSectionTitle() {
    with (_win) {
        switch (activeSidebarSection) {
        case "project":
            return "Project"
        case "layers":
            return "Layers"
        case "resources":
            return "Resources"
        case "outline":
            return "Outline"
        case "preview":
            return "Preview"
        case "deviceModel":
            return "设备模型"
        case "fbEditor":
            return "FB 编辑器"
        default:
            return "Library"
        }
        }
}

function sidebarSectionDescription() {
    with (_win) {
        switch (activeSidebarSection) {
        case "project":
            return "Project actions, template-based pages, and workspace state."
        case "layers":
            return "Inspect the current page stacking order and selection."
        case "resources":
            return "Browse runtime SVG assets and frozen resource metadata."
        case "outline":
            return "Navigate page-level structure without leaving the canvas."
        case "preview":
            return "Keep runtime-facing template context visible without leaving the editor."
        case "deviceModel":
            return "IEC 61499 设备模型编辑"
        case "fbEditor":
            return "功能块编排与连接"
        default:
            return "Insert industrial layout blocks, monitoring components, process glyphs, and icons."
        }
        }
}

function addComponent(kind, label, fill, options) {
    with (_win) {
        var insertionOptions = options || {}
        var x = insertionOptions.x !== undefined ? insertionOptions.x : (80 + (nextComponentIndex % 4) * 36)
        var y = insertionOptions.y !== undefined ? insertionOptions.y : (80 + (nextComponentIndex % 5) * 28)
        var widgetData = null

        if (insertionOptions.forceDesignerNode === true || !kindUsesWidgetFactory(kind)) {
            widgetData = createDesignerNodeData(kind, label, fill, x, y, insertionOptions.width, insertionOptions.height, insertionOptions.properties || {})
        } else {
            widgetData = widgetFactoryRef.createWidget(kind, x, y)
            if (!widgetData || !widgetData.id) {
                widgetData = createDesignerNodeData(kind, label, fill, x, y, insertionOptions.width, insertionOptions.height, insertionOptions.properties || {})
            } else {
                var nextProperties = Object.assign({}, widgetData.properties || {}, insertionOptions.properties || {})
                var defaultIconFile = kindDefaultIconFile(kind)
                if (!nextProperties.iconSource && defaultIconFile.length > 0) {
                    nextProperties.iconSource = assetUrl(defaultIconFile)
                }
                widgetData.properties = nextProperties
            }
        }

        if (!widgetData || !widgetData.id) {
            statusMessage = "Failed to create component"
            return
        }

        setWidgetDisplayLabel(widgetData, insertionOptions.instanceLabel || (label + " " + nextComponentIndex))
        var componentMeta = resolveComponentMetadata(kind)
        // #1177 阶段 B：资产组件按 catalog 的 designerEntryUri 真实渲染（设计态预览），
        // componentMetadataFor 仅查 builtin 注册表、对资产返回空，故在此按资产字段构造 componentMeta 并强制 useReal。
        if (insertionOptions.fromAssetCatalog) {
            var _adi = insertionOptions.designerEntryUri || ""
            var _ari = insertionOptions.runtimeEntryUri || ""
            componentMeta = {
                type: kind,
                name: label,
                designerEntryUri: _adi,
                runtimeEntryUri: _ari,
                runtimeEntry: _ari
            }
        }
        var useReal = insertionOptions.fromAssetCatalog
            ? true
            : (componentMeta && componentMeta.runtimeEntry && String(componentMeta.runtimeEntry).length > 0)
        var item = useReal
            ? realWidgetComponent.createObject(canvasItemsLayerRef, {
                "nodeId": widgetData.id,
                "nodeLabel": widgetDisplayLabel(widgetData, label),
                "nodeKind": kind,
                "nodeFill": fill,
                "nodeZIndex": layerModel.count,
                "nodeLocked": widgetData.locked === true,
                "nodeVisible": widgetData.visible !== false,
                "nodeData": widgetData,
                "x": widgetData.x,
                "y": widgetData.y,
                "width": widgetData.width,
                "height": widgetData.height,
                "componentMetadata": componentMeta,
                "componentProperties": widgetData.properties || {}
            })
            : canvasNodeComponent.createObject(canvasItemsLayerRef, {
                "nodeId": widgetData.id,
                "nodeLabel": widgetDisplayLabel(widgetData, label),
                "nodeKind": kind,
                "nodeFill": fill,
                "nodeZIndex": layerModel.count,
                "nodeLocked": widgetData.locked === true,
                "nodeVisible": widgetData.visible !== false,
                "nodeData": widgetData,
                "x": widgetData.x,
                "y": widgetData.y,
                "width": widgetData.width,
                "height": widgetData.height
            })

        if (!item) {
            statusMessage = "Failed to create component"
            return
        }

        layerModel.append({
            "nodeId": item.nodeId,
            "title": item.nodeLabel,
            "kind": item.nodeKind,
            "xPos": Math.round(item.x),
            "yPos": Math.round(item.y),
            "zPos": item.nodeZIndex,
            "isLocked": item.nodeLocked,
            "isVisible": item.nodeVisible
        })
        selectCanvasItem(item, "Added " + item.nodeLabel)
        normalizeZOrder()
        nextComponentIndex += 1
        projectDirty = true
        saveCurrentPageState()
        return item
        }
}

function addPresetComponent(presetGroup, kind, label, fill, options) {
    with (_win) {
        var insertionOptions = Object.assign({}, options || {})
        var nextProperties = Object.assign({}, insertionOptions.properties || {})
        nextProperties.presetGroup = presetGroup
        insertionOptions.properties = nextProperties
        insertionOptions.instanceLabel = label
        return addComponent(kind, label, fill, insertionOptions)
        }
}

function ensureLibrarySelection() {
    with (_win) {
        if (selectedLibraryKind.length > 0 || libraryModel.count === 0) {
            return
        }

        var entry = libraryModel.get(0)
        selectedLibraryKind = entry.kind
        selectedLibraryLabel = entry.label
        selectedLibraryCategory = entry.category || ""
        selectedLibraryDetail = entry.detail || ""
        selectedLibrarySourceType = entry.sourceType || "widget"
        selectedLibraryAssetFile = entry.assetFile || ""
        selectedLibraryFill = entry.fill
        }
}

function selectLibraryEntry(kind, label, fill, category, detail, sourceType, assetFile) {
    with (_win) {
        selectedLibraryKind = kind
        selectedLibraryLabel = label
        selectedLibraryCategory = category || ""
        selectedLibraryDetail = detail || ""
        selectedLibrarySourceType = sourceType || "widget"
        selectedLibraryAssetFile = assetFile || ""
        selectedLibraryFill = fill
        statusMessage = "Library focus: " + label + (category ? (" [" + category + "]") : "")
        }
}

function presetConfigFor(presetKind) {
    with (_win) {
        if (p0PresetConfigs[presetKind]) {
            return Object.assign({}, p0PresetConfigs[presetKind])
        }
        if (p0OverviewPresetConfigs[presetKind]) {
            return Object.assign({}, p0OverviewPresetConfigs[presetKind])
        }
        if (p0VideoPresetConfigs[presetKind]) {
            return Object.assign({}, p0VideoPresetConfigs[presetKind])
        }
        return ({})
        }
}

function updatePresetConfig(presetKind, key, value) {
    with (_win) {
        if (p0PresetConfigs[presetKind]) {
            var processConfigs = Object.assign({}, p0PresetConfigs)
            var processPresetConfig = Object.assign({}, processConfigs[presetKind] || {})
            processPresetConfig[key] = value
            processConfigs[presetKind] = processPresetConfig
            p0PresetConfigs = processConfigs
        } else if (p0OverviewPresetConfigs[presetKind]) {
            var overviewConfigs = Object.assign({}, p0OverviewPresetConfigs)
            var overviewPresetConfig = Object.assign({}, overviewConfigs[presetKind] || {})
            overviewPresetConfig[key] = value
            overviewConfigs[presetKind] = overviewPresetConfig
            p0OverviewPresetConfigs = overviewConfigs
        } else if (p0VideoPresetConfigs[presetKind]) {
            var videoConfigs = Object.assign({}, p0VideoPresetConfigs)
            var videoPresetConfig = Object.assign({}, videoConfigs[presetKind] || {})
            videoPresetConfig[key] = value
            videoConfigs[presetKind] = videoPresetConfig
            p0VideoPresetConfigs = videoConfigs
        }
        statusMessage = "Updated preset parameter " + key
        }
}

function parsePresetInteger(text, fallbackValue, minimumValue) {
    with (_win) {
        var parsed = parseInt(text)
        if (isNaN(parsed)) {
            return fallbackValue
        }
        return Math.max(minimumValue, parsed)
        }
}

function insertP0Preset(presetKind) {
    with (_win) {
        return _Presets.insertP0Preset(presetKind, presetInsertContext())
        }
}

function insertOverviewP0Preset(presetKind) {
    with (_win) {
        return _Presets.insertOverviewP0Preset(presetKind, presetInsertContext())
        }
}

function insertVideoP0Preset(presetKind) {
    with (_win) {
        return _Presets.insertVideoP0Preset(presetKind, presetInsertContext())
        }
}

function applyTemplateToCurrentPage(templateKey) {
    with (_win) {
        if (pages.length === 0) {
            return
        }
        saveCurrentPageState()
        var nextPages = pages.slice()
        var nextPage = Object.assign({}, nextPages[currentPageIndex])
        nextPage.templateType = templateKey
        nextPage.background = { color: templateMeta(templateKey).background }
        nextPage.items = templateStarterItems(templateKey)
        nextPages[currentPageIndex] = nextPage
        pages = nextPages
        syncPageModel()
        selectedTemplateKey = templateKey
        rebuildLibraryModel()
        rebuildAssetModel()
        loadComponents(nextPage.items)
        fitCanvasToViewport()
        projectDirty = true
        statusMessage = "Applied " + templateLabel(templateKey) + " to current page"
        }
}

function buildP0StarterOnCurrentPage() {
    with (_win) {
        applyTemplateToCurrentPage("process-p0")
        statusMessage = "Built P0 starter layout on current page"
        }
}

function buildP0AssemblyOnCurrentPage() {
    with (_win) {
        buildP0StarterOnCurrentPage()
        insertP0Preset("P0PresetMainline")
        insertP0Preset("P0PresetCrusher")
        insertP0Preset("P0PresetFeederTransfer")
        insertP0Preset("P0PresetDualSilo")
        insertP0Preset("P0PresetRouteAnnotation")
        addPresetComponent("P0 Assembly", "TextLabel", "P0 Assembly Header", "#70b8ff", { x: 110, y: 148, width: 320, height: 34, properties: { text: "P0 MAINLINE / CRUSHING / TRANSFER / STORAGE" } })
        addPresetComponent("P0 Assembly", "TextLabel", "P0 Route Strip", "#70b8ff", { x: 930, y: 354, width: 308, height: 34, properties: { text: "Split core / Route A active / Route B standby" } })
        selectLibraryEntry("P0PresetMainline", "Mainline Conveyor Preset", "#3dd3b8", "P0 Presets", "Mainline belt segment with route marker for the P0 process page", "preset", "")
        saveCurrentPageState()
        statusMessage = "Built P0 starter assembly with preset blocks"
        }
}

function rebuildP0AssemblyFromPresetDefaults() {
    with (_win) {
        buildP0AssemblyOnCurrentPage()
        statusMessage = "Rebuilt P0 assembly using current preset defaults"
        }
}

function buildOverviewP0StarterOnCurrentPage() {
    with (_win) {
        applyTemplateToCurrentPage("overview-p0")
        statusMessage = "Built P0 overview starter layout on current page"
        }
}

function buildOverviewP0AssemblyOnCurrentPage() {
    with (_win) {
        buildOverviewP0StarterOnCurrentPage()
        insertOverviewP0Preset("P0OverviewPresetHeader")
        insertOverviewP0Preset("P0OverviewPresetKpiBand")
        insertOverviewP0Preset("P0OverviewPresetAreaMatrix")
        insertOverviewP0Preset("P0OverviewPresetAlertRail")
        addPresetComponent("P0 Overview Assembly", "HyIndustrialOverviewBottomSummary", "Overview Summary Strip", "#27c89f", {
            x: 64,
            y: 852,
            width: 1670,
            height: 110,
            properties: {
                libraryCategory: "P0 Overview Presets",
                templateVariant: "overview-p0"
            }
        })
        addPresetComponent("P0 Overview Assembly", "TextLabel", "P0 Overview Assembly Header", "#70b8ff", {
            x: 84,
            y: 118,
            width: 428,
            height: 32,
            properties: { text: "P0 OVERVIEW / KPI / AREA MATRIX / DISPATCH RAIL" }
        })
        selectLibraryEntry("P0OverviewPresetHeader", "Command Header Preset", "#35b8ff", "P0 Overview Presets", "Command header preset for the second P0 overview page", "preset", "")
        saveCurrentPageState()
        statusMessage = "Built P0 overview assembly with preset blocks"
        }
}

function rebuildOverviewP0AssemblyFromPresetDefaults() {
    with (_win) {
        buildOverviewP0AssemblyOnCurrentPage()
        statusMessage = "Rebuilt P0 overview assembly using current preset defaults"
        }
}

function buildVideoP0StarterOnCurrentPage() {
    with (_win) {
        applyTemplateToCurrentPage("video-p0")
        statusMessage = "Built P0 video starter layout on current page"
        }
}

function buildVideoP0AssemblyOnCurrentPage() {
    with (_win) {
        buildVideoP0StarterOnCurrentPage()
        insertVideoP0Preset("P0VideoPresetHeader")
        insertVideoP0Preset("P0VideoPresetWall")
        insertVideoP0Preset("P0VideoPresetRail")
        insertVideoP0Preset("P0VideoPresetBand")
        selectLibraryEntry("P0VideoPresetHeader", "Video Header Preset", "#5d9fff", "P0 Video Presets", "Command header preset for the third P0 video page", "preset", "")
        saveCurrentPageState()
        statusMessage = "Built P0 video assembly with preset blocks"
        }
}

function insertSelectedLibraryItem() {
    with (_win) {
        ensureLibrarySelection()
        if (selectedLibraryKind.length === 0) {
            statusMessage = "No library component selected"
            return
        }

        if (selectedLibrarySourceType === "preset") {
            if (!insertP0Preset(selectedLibraryKind) && !insertOverviewP0Preset(selectedLibraryKind) && !insertVideoP0Preset(selectedLibraryKind)) {
                statusMessage = "Preset is not available"
            }
            return
        }

        if (selectedLibrarySourceType === "asset") {
            addComponent("AssetIcon", selectedLibraryLabel, selectedLibraryFill, {
                forceDesignerNode: true,
                width: 132,
                height: 108,
                properties: {
                    title: selectedLibraryLabel,
                    assetSource: assetUrl(selectedLibraryAssetFile),
                    assetCategory: selectedLibraryCategory
                }
            })
            statusMessage = "Inserted asset " + selectedLibraryLabel
            return
        }

        addComponent(selectedLibraryKind, selectedLibraryLabel, selectedLibraryFill, {
            properties: {
                libraryCategory: selectedLibraryCategory
            }
        })
        }
}

function insertWidgetComponent(widgetType, displayName, widgetInfo) {
    with (_win) {
        if (!widgetType || widgetType.length === 0) {
            statusMessage = "No widget type specified"
            return
        }

        var fromAsset = !!(widgetInfo && widgetInfo.fromAssetCatalog)
        // 从 _widgetFactory 获取元数据确定默认大小
        var meta = (typeof _widgetFactory !== "undefined" && _widgetFactory.widgetMeta)
            ? _widgetFactory.widgetMeta(widgetType)
            : ({})
        var defaultW = meta && meta.defaultSize ? meta.defaultSize.width : 140
        var defaultH = meta && meta.defaultSize ? meta.defaultSize.height : 92
        if (widgetInfo && widgetInfo.defaultSize && widgetInfo.defaultSize.width > 0) {
            defaultW = widgetInfo.defaultSize.width
            defaultH = widgetInfo.defaultSize.height || defaultW * 0.6
        }

        var props = {
            libraryCategory: (widgetInfo && widgetInfo.category) || meta.category || ""
        }

        // 保留双击插入的 asset catalog 字段，并按预览类型补齐设计态默认量
        if (fromAsset) {
            props.assetId = (widgetInfo && widgetInfo.assetId) || ""
            props.fromAssetCatalog = true
            props.runtimeEntryUri = (widgetInfo && widgetInfo.runtimeEntryUri) || ""
            props.designerEntryUri = (widgetInfo && widgetInfo.designerEntryUri) || ""
            var _adef = assetComponentProperties((widgetInfo && widgetInfo.designerEntryUri) || "", displayName, (widgetInfo && widgetInfo.description) || "")
            for (var _k in _adef) props[_k] = _adef[_k]
        }

        addComponent(widgetType, displayName, "#2563eb", {
            width: defaultW,
            height: defaultH,
            properties: props,
            fromAssetCatalog: fromAsset,
            designerEntryUri: (widgetInfo && widgetInfo.designerEntryUri) || "",
            runtimeEntryUri: (widgetInfo && widgetInfo.runtimeEntryUri) || ""
        })
        statusMessage = "Inserted widget " + displayName
        }
}

// #1177 阶段 B：套件（多组件分组）展开为一组资产组件，按网格偏移逐一真实渲染。
function insertWidgetKit(kitInfo, baseX, baseY) {
    with (_win) {
        if (!kitInfo || !kitInfo.componentIds || kitInfo.componentIds.length === 0) {
            statusMessage = "Empty kit"
            return
        }
        var gap = 24
        var cols = 2
        var baseXv = (baseX !== undefined && baseX !== null) ? baseX : 80
        var baseYv = (baseY !== undefined && baseY !== null) ? baseY : 80
        for (var i = 0; i < kitInfo.componentIds.length; ++i) {
            var info = assetComponentCatalogInfo(kitInfo.componentIds[i])
            if (!info) { statusMessage = "Kit component not found: " + kitInfo.componentIds[i]; continue }
            var col = i % cols
            var row = Math.floor(i / cols)
            var x = baseXv + col * (info.defaultWidth + gap)
            var y = baseYv + row * (info.defaultHeight + gap)
            insertWidgetComponentAt({
                id: info.id,
                assetId: info.id,
                type: info.type,
                displayName: info.name,
                category: info.category,
                description: info.description,
                defaultSize: { width: info.defaultWidth, height: info.defaultHeight },
                fromAssetCatalog: true,
                runtimeEntryUri: info.runtimeEntryUri,
                designerEntryUri: info.designerEntryUri,
                name: info.type
            }, x, y)
        }
        statusMessage = "Inserted kit " + (kitInfo.kitName || kitInfo.kitId || "")
    }
}

// #1177 阶段 B：从规范资产目录按 componentId 解析组件快照（designerEntryUri / 默认尺寸等）。
function assetComponentCatalogInfo(componentId) {
    var cat = (typeof projectDocumentControllerRef !== "undefined" && projectDocumentControllerRef && projectDocumentControllerRef.assetCatalog)
        ? projectDocumentControllerRef.assetCatalog() : null
    if (!cat) return null
    var comps = cat.components || []
    for (var i = 0; i < comps.length; ++i) {
        if ((comps[i].id || "") === componentId) {
            var c = comps[i]
            return {
                id: c.id,
                type: c.type || c.id,
                name: c.name || c.id,
                category: c.category || "工业资产",
                description: c.description || "",
                designerEntryUri: c.designerEntryUri || "",
                runtimeEntryUri: c.runtimeEntryUri || "",
                defaultWidth: c.defaultWidth || 200,
                defaultHeight: c.defaultHeight || 110
            }
        }
    }
    return null
}

// #1177 阶段 B：按预览类型构造设计态默认量（快照不携带 defaultProperties，故在此按 catalog 预览类型补齐）。
function assetComponentProperties(designerEntryUri, name, description) {
    var uri = designerEntryUri || ""
    if (uri.indexOf("HyIndustrialPumpPreview") >= 0) {
        return { running: true, fault: false, pressure: 0.42, flow: 125 }
    }
    if (uri.indexOf("HyIndustrialMetricCardPreview") >= 0) {
        return { title: name || "指标卡", unit: "MPa", value: 0.42, status: "normal" }
    }
    if (uri.indexOf("HyIndustrialStatusLightPreview") >= 0) {
        return { title: name || "状态灯", label: name || "状态灯", on: true, status: "normal" }
    }
    if (uri.indexOf("HyIndustrialLabeledValuePreview") >= 0) {
        return { title: name || "标签数值", label: name || "标签数值", value: "--", unit: "", status: "normal" }
    }
    return { title: name || "资产组件", body: description || "" }
}

function insertWidgetComponentAt(widgetInfo, dropX, dropY) {
    with (_win) {
        // #1177 阶段 B：套件按 componentIds 展开为一组资产组件（一次性放置）。
        if (widgetInfo && widgetInfo.fromAssetKit) {
            insertWidgetKit(widgetInfo, dropX, dropY)
            return
        }
        if (!widgetInfo || !widgetInfo.type || widgetInfo.type.length === 0) {
            statusMessage = "No widget type specified"
            return
        }

        var widgetType = widgetInfo.type
        var displayName = widgetInfo.displayName || widgetInfo.type || ""
        var fromAsset = !!widgetInfo.fromAssetCatalog

        var defaultW = 140
        var defaultH = 92
        if (widgetInfo.defaultSize && widgetInfo.defaultSize.width > 0) {
            defaultW = widgetInfo.defaultSize.width
            defaultH = widgetInfo.defaultSize.height || defaultW * 0.6
        } else if (!fromAsset) {
            var meta = (typeof _widgetFactory !== "undefined" && _widgetFactory.widgetMeta)
                ? _widgetFactory.widgetMeta(widgetType)
                : ({})
            defaultW = meta && meta.defaultSize ? meta.defaultSize.width : 140
            defaultH = meta && meta.defaultSize ? meta.defaultSize.height : 92
        }

        var extraProps = {
            libraryCategory: widgetInfo.category || ""
        }
        if (fromAsset) {
            extraProps.assetId = widgetInfo.assetId || ""
            extraProps.fromAssetCatalog = true
            extraProps.runtimeEntryUri = widgetInfo.runtimeEntryUri || ""
            extraProps.designerEntryUri = widgetInfo.designerEntryUri || ""
            // 按预览类型补齐设计态默认量（快照不携带 defaultProperties）。
            var _adef = assetComponentProperties(widgetInfo.designerEntryUri, displayName, widgetInfo.description)
            for (var _k in _adef) extraProps[_k] = _adef[_k]
        }

        addComponent(widgetType, displayName, "#2563eb", {
            x: dropX,
            y: dropY,
            width: defaultW,
            height: defaultH,
            properties: extraProps,
            fromAssetCatalog: fromAsset,
            designerEntryUri: widgetInfo.designerEntryUri || "",
            runtimeEntryUri: widgetInfo.runtimeEntryUri || ""
        })
        statusMessage = "Dropped widget " + displayName + " at (" + dropX + ", " + dropY + ")"
        }
}

function selectCanvasItem(item, message) {
    with (_win) {
        selectedItem = item
        initializeBindingActionInspectorState()
        if (message && message.length > 0) {
            statusMessage = message
        } else if (item) {
            statusMessage = "Selected " + item.nodeLabel
        } else {
            statusMessage = "Selection cleared"
        }
        }
}

// #1222 Round-5 P0-C：**纯**会话状态清除，无任何对话框/创建副作用。
//
// 此前 `resetProject()` 被 ordinary canonical open 与迁移成功路径当作「纯重置」
// 调用，但它结尾会 `newProjectDialog.open()` —— 打开既有/迁移项目时会弹出
// New Project 对话框，属错误副作用。现拆为：
//   - clearProjectSession()  纯清除（本函数）
//   - resetProject()         用户动作 = 纯清除 + 打开 New Project 对话框
function clearProjectSession() {
    with (_win) {
        while (canvasItemsLayerRef.children.length > 0) {
            canvasItemsLayerRef.children[0].destroy()
        }
        layerModel.clear()
        selectedItem = null
        nextComponentIndex = 1
        currentProjectName = "Untitled Project"
        currentProjectAuthor = ""
        currentProjectVersion = "0.1.0"
        currentProjectDescription = ""
        currentProjectCreated = ""
        currentProjectModified = ""
        currentProjectFile = ""
        projectDirty = false
        currentPageIndex = 0
        projectTags = []
        selectedProjectTagIndex = -1
        selectedTemplateKey = "overview"
        pages = []
        // #1222 Round-5 P0-A：canonical 会话权威必须随纯清除一并复位，
        // 否则 New Project 会继承上一个已打开工程的 id/content/data/monitoring。
        currentProjectDocument = ({})
        canonicalContentCache = ({})
        currentProjectId = ""
        syncPageModel()
        resetCanvasViewport()
        Qt.callLater(fitCanvasToViewport)
        statusMessage = "Started a new project"
        }
}

function resetProject() {
    with (_win) {
        clearProjectSession()
        newProjectDialog.open()
        }
}

function createNewProject(name, author, description, version, templateKey) {
    with (_win) {
        // #1222 Round-5 P0-A：显式清除 canonical 会话权威（document / cache /
        // projectId）。`resetProject()` 是本动作的用户入口且已清除，但
        // `createNewProject` 亦可能被直接调用（如 HyNewProjectDialog 处理器），
        // 因此在此再保证一次：新建工程绝不继承上一个工程的 id/content/
        // data/monitoring，避免跨工程权威状态污染。
        currentProjectDocument = ({})
        canonicalContentCache = ({})
        currentProjectId = ""
        currentProjectName = name || "Untitled Project"
        currentProjectAuthor = author || ""
        currentProjectDescription = description || ""
        currentProjectVersion = version || "1.0.0"
        var now = new Date().toISOString()
        currentProjectCreated = now
        currentProjectModified = now
        currentPageIndex = 0
        projectTags = []
        selectedProjectTagIndex = -1
        selectedTemplateKey = templateKey || "overview"

        // 调用 C++ 后台工程服务创建项目
        try {
            var result = projectDocumentControllerRef.createProject(currentProjectName, currentProjectDescription, currentProjectAuthor)
            if (result && result.projectId) {
                currentProjectFile = String(result.projectId)
                statusMessage = "Created project via service: " + currentProjectName
            }
        } catch (e) {
            console.warn("createProject via service failed, continuing with local state only:", e)
        }

        pages = [makeDefaultPage(0, templateKey || "overview")]
        pages[0].items = templateStarterItems(templateKey || "overview")
        syncPageModel()
        rebuildLibraryModel()
        rebuildAssetModel()
        loadComponents(pages[0].items)
        resetCanvasViewport()
        Qt.callLater(fitCanvasToViewport)
        statusMessage = "Created new project: " + currentProjectName
        }
}

function renamePage(index, newTitle) {
    with (_win) {
        if (index < 0 || index >= pages.length) return
        if (!newTitle || newTitle.trim().length === 0) return
        var nextPages = pages.slice()
        var page = Object.assign({}, nextPages[index])
        page.title = newTitle.trim()
        nextPages[index] = page
        pages = nextPages
        syncPageModel()
        projectDirty = true
        statusMessage = "Renamed page to \"" + newTitle.trim() + "\""
        }
}

function doRemoveCurrentPage() {
    with (_win) {
        if (pages.length <= 1) {
            statusMessage = "At least one page is required"
            return
        }
        removeCurrentPage()
        }
}

function showConfirmRemoveDialog() {
    with (_win) {
        confirmRemoveDialog.open()
        }
}

function removeSelected() {
    with (_win) {
        if (!selectedItem) {
            statusMessage = "Nothing selected"
            return
        }
        selectedItem.removeLayer()
        selectedItem.destroy()
        normalizeZOrder()
        projectDirty = true
        saveCurrentPageState()
        statusMessage = "Component removed"
        }
}

function clearSelection() {
    with (_win) {
        selectCanvasItem(null, "Selection cleared")
        }
}

function duplicateSelected() {
    with (_win) {
        if (!selectedItem) {
            statusMessage = "Nothing selected"
            return
        }

        var componentMeta = resolveComponentMetadata(selectedItem.nodeKind)
        var useReal = (componentMeta && componentMeta.runtimeEntry && String(componentMeta.runtimeEntry).length > 0)
        var item = useReal
            ? realWidgetComponent.createObject(canvasItemsLayerRef, {
                "nodeId": "widget-" + nextComponentIndex,
                "nodeLabel": selectedItem.nodeLabel + " Copy",
                "nodeKind": selectedItem.nodeKind,
                "nodeFill": selectedItem.nodeFill,
                "nodeZIndex": selectedItem.nodeZIndex + 1,
                "nodeLocked": false,
                "nodeVisible": true,
                "nodeData": cloneData(selectedItem.nodeData || {}),
                "x": Math.min(selectedItem.x + 28, canvasDropZoneRef.width - selectedItem.width),
                "y": Math.min(selectedItem.y + 28, canvasDropZoneRef.height - selectedItem.height),
                "width": selectedItem.width,
                "height": selectedItem.height,
                "componentMetadata": componentMeta,
                "componentProperties": selectedItem.nodeData.properties || {}
            })
            : canvasNodeComponent.createObject(canvasItemsLayerRef, {
                "nodeId": "widget-" + nextComponentIndex,
                "nodeLabel": selectedItem.nodeLabel + " Copy",
                "nodeKind": selectedItem.nodeKind,
                "nodeFill": selectedItem.nodeFill,
                "nodeZIndex": selectedItem.nodeZIndex + 1,
                "nodeLocked": false,
                "nodeVisible": true,
                "nodeData": cloneData(selectedItem.nodeData || {}),
                "x": Math.min(selectedItem.x + 28, canvasDropZoneRef.width - selectedItem.width),
                "y": Math.min(selectedItem.y + 28, canvasDropZoneRef.height - selectedItem.height),
                "width": selectedItem.width,
                "height": selectedItem.height
            })

        if (!item) {
            statusMessage = "Duplicate failed"
            return
        }

        item.nodeData.id = item.nodeId
        item.nodeData.x = item.x
        item.nodeData.y = item.y
        item.nodeData.width = item.width
        item.nodeData.height = item.height
        setWidgetDisplayLabel(item.nodeData, item.nodeLabel)

        layerModel.append({
            "nodeId": item.nodeId,
            "title": item.nodeLabel,
            "kind": item.nodeKind,
            "xPos": Math.round(item.x),
            "yPos": Math.round(item.y),
            "zPos": item.nodeZIndex,
            "isLocked": item.nodeLocked,
            "isVisible": item.nodeVisible
        })
        selectCanvasItem(item, "Duplicated " + item.nodeLabel)
        normalizeZOrder()
        nextComponentIndex += 1
        projectDirty = true
        saveCurrentPageState()
        }
}

function designerNodes() {
    with (_win) {
        var nodes = []
        for (var i = 0; i < canvasItemsLayerRef.children.length; ++i) {
            var child = canvasItemsLayerRef.children[i]
            if (child && child.nodeId) {
                nodes.push(child)
            }
        }
        return nodes
        }
}

function normalizeZOrder() {
    with (_win) {
        var nodes = designerNodes()
        nodes.sort(function(a, b) {
            if (a.nodeZIndex === b.nodeZIndex) {
                return a.nodeId < b.nodeId ? -1 : 1
            }
            return a.nodeZIndex - b.nodeZIndex
        })

        for (var i = 0; i < nodes.length; ++i) {
            nodes[i].nodeZIndex = i
            nodes[i].z = i
            nodes[i].syncLayer()
        }
        }
}

function moveSelectedInZ(delta) {
    with (_win) {
        if (!selectedItem) {
            statusMessage = "Nothing selected"
            return
        }

        selectedItem.nodeZIndex = Math.max(0, selectedItem.nodeZIndex + delta)
        normalizeZOrder()
        projectDirty = true
        saveCurrentPageState()
        statusMessage = delta > 0 ? "Brought forward " + selectedItem.nodeLabel : "Sent backward " + selectedItem.nodeLabel
        }
}

function setSelectedLocked(locked) {
    with (_win) {
        if (!selectedItem) {
            statusMessage = "Nothing selected"
            return
        }

        selectedItem.nodeLocked = locked
        selectedItem.syncLayer()
        projectDirty = true
        saveCurrentPageState()
        statusMessage = locked ? ("Locked " + selectedItem.nodeLabel) : ("Unlocked " + selectedItem.nodeLabel)
        }
}

function setSelectedVisible(visible) {
    with (_win) {
        if (!selectedItem) {
            statusMessage = "Nothing selected"
            return
        }

        selectedItem.nodeVisible = visible
        selectedItem.visible = visible
        selectedItem.syncLayer()
        projectDirty = true
        saveCurrentPageState()
        statusMessage = visible ? ("Shown " + selectedItem.nodeLabel) : ("Hidden " + selectedItem.nodeLabel)
        if (!visible) {
            clearSelection()
        }
        }
}

function fitCanvasToViewport() {
    with (_win) {
        if (!canvasViewportRef || canvasViewportRef.width <= 0 || canvasViewportRef.height <= 0) {
            return
        }

        var fit = Math.min(
            Math.max((canvasViewportRef.width - 48) / Math.max(currentPageWidth, 1), 0.1),
            Math.max((canvasViewportRef.height - 48) / Math.max(currentPageHeight, 1), 0.1)
        ) * 100
        canvasZoom = Math.max(25, Math.min(300, Math.round(fit / 5) * 5))
        canvasPanX = 0
        canvasPanY = 0
        statusMessage = "Viewport fitted to page"
        }
}

function resetCanvasViewport() {
    with (_win) {
        canvasZoom = 100
        canvasPanX = 0
        canvasPanY = 0
        statusMessage = "Viewport reset"
        }
}

function parseWholeNumber(text, fallbackValue) {
    with (_win) {
        return _Metadata.parseWholeNumber(text, fallbackValue)
        }
}

function metadataEditableFields(metadata) {
    with (_win) {
        return _Metadata.metadataEditableFields(metadata)
        }
}

function metadataFieldGroupKey(fieldName, fieldType) {
    with (_win) {
        return _Metadata.metadataFieldGroupKey(fieldName, fieldType)
        }
}

function metadataEditableFieldGroups(metadata) {
    with (_win) {
        return _Metadata.metadataEditableFieldGroups(metadata)
        }
}

function metadataFieldChoices(fieldType) {
    with (_win) {
        return _Metadata.metadataFieldChoices(fieldType)
        }
}

function metadataBindablePropertyNames(metadata) {
    with (_win) {
        return _Metadata.metadataBindablePropertyNames(metadata)
        }
}

function metadataBindableValueType(metadata, propertyName) {
    with (_win) {
        return _Metadata.metadataBindableValueType(metadata, propertyName)
        }
}

function metadataActionTriggerNames(metadata) {
    with (_win) {
        return _Metadata.metadataActionTriggerNames(metadata)
        }
}

function currentBindingFor(propertyName) {
    with (_win) {
        if (!selectedItem || !selectedItem.nodeData) {
            return null
        }
        var bindingMap = selectedItem.nodeData.bindings || rebuildBindingsFromModels(selectedItem.nodeData.bindingModels || [], {})
        return bindingMap[propertyName] || null
        }
}

function currentActionFor(triggerName) {
    with (_win) {
        if (!selectedItem || !selectedItem.nodeData) {
            return null
        }
        var actionMap = selectedItem.nodeData.actions || rebuildActionsFromModels(selectedItem.nodeData.actionModels || [], {})
        if (!actionMap[triggerName]) {
            return null
        }
        if (Array.isArray(actionMap[triggerName])) {
            return actionMap[triggerName].length > 0 ? actionMap[triggerName][0] : null
        }
        return actionMap[triggerName]
        }
}

function normalizeInspectorActionValue(rawValue) {
    with (_win) {
        var valueText = String(rawValue)
        var lowered = valueText.toLowerCase()
        if (lowered === "true") {
            return true
        }
        if (lowered === "false") {
            return false
        }
        var parsedNumber = parseFloat(valueText)
        if (!isNaN(parsedNumber) && valueText.length > 0 && String(parsedNumber) === valueText) {
            return parsedNumber
        }
        return rawValue
        }
}

function setInspectorBindingProperty(propertyName) {
    with (_win) {
        inspectorBindingProperty = propertyName || ""
        var currentBinding = currentBindingFor(inspectorBindingProperty)
        inspectorBindingTag = currentBinding && currentBinding.tag ? String(currentBinding.tag) : ""
        inspectorBindingSourcePath = currentBinding && currentBinding.sourcePath ? String(currentBinding.sourcePath) : ""
        inspectorBindingFallback = currentBinding && currentBinding.fallbackValue !== undefined ? String(currentBinding.fallbackValue) : ""
        inspectorBindingTransformExpression = currentBinding && currentBinding.transformExpression !== undefined ? String(currentBinding.transformExpression) : ""
        inspectorBindingEnabled = currentBinding && currentBinding.enabled !== undefined ? (currentBinding.enabled !== false) : true
        }
}

function setInspectorActionTrigger(triggerName) {
    with (_win) {
        inspectorActionTrigger = triggerName || ""
        var currentAction = currentActionFor(inspectorActionTrigger)
        inspectorActionType = currentAction && currentAction.type ? String(currentAction.type) : "setProperty"
        inspectorActionTarget = currentAction && currentAction.targetId ? String(currentAction.targetId) : ""
        inspectorActionProperty = currentAction && currentAction.property ? String(currentAction.property) : ""
        inspectorActionValue = currentAction && currentAction.value !== undefined ? String(currentAction.value) : ""
        }
}

function clearInspectorBindingEditor() {
    with (_win) {
        if (!selectedItem) {
            inspectorBindingProperty = ""
            inspectorBindingTag = ""
            inspectorBindingSourcePath = ""
            inspectorBindingFallback = ""
            inspectorBindingTransformExpression = ""
            inspectorBindingEnabled = true
            return
        }

        if (inspectorBindingPropertyOptions.length > 0) {
            inspectorBindingProperty = inspectorBindingPropertyOptions[0]
        } else {
            inspectorBindingProperty = ""
        }
        inspectorBindingTag = ""
        inspectorBindingSourcePath = ""
        inspectorBindingFallback = ""
        inspectorBindingTransformExpression = ""
        inspectorBindingEnabled = true
        }
}

function clearInspectorActionEditor() {
    with (_win) {
        if (!selectedItem) {
            inspectorActionTrigger = ""
            inspectorActionType = "setProperty"
            inspectorActionTarget = ""
            inspectorActionProperty = ""
            inspectorActionValue = ""
            return
        }

        if (inspectorActionTriggerOptions.length > 0) {
            inspectorActionTrigger = inspectorActionTriggerOptions[0]
        } else {
            inspectorActionTrigger = ""
        }
        inspectorActionType = "setProperty"
        inspectorActionTarget = ""
        inspectorActionProperty = ""
        inspectorActionValue = ""
        }
}

function initializeBindingActionInspectorState() {
    with (_win) {
        if (!selectedItem) {
            inspectorBindingProperty = ""
            inspectorBindingTag = ""
            inspectorActionTrigger = ""
            inspectorActionType = "setProperty"
            inspectorActionTarget = ""
            inspectorActionProperty = ""
            inspectorActionValue = ""
            return
        }

        if (inspectorBindingPropertyOptions.length > 0) {
            setInspectorBindingProperty(inspectorBindingPropertyOptions[0])
        } else {
            inspectorBindingProperty = ""
            inspectorBindingTag = ""
        }

        if (inspectorActionTriggerOptions.length > 0) {
            setInspectorActionTrigger(inspectorActionTriggerOptions[0])
        } else {
            inspectorActionTrigger = ""
            inspectorActionType = "setProperty"
            inspectorActionTarget = ""
            inspectorActionProperty = ""
            inspectorActionValue = ""
        }
        }
}

function deriveBindingModels(bindingMap, existingModels, widgetId) {
    with (_win) {
        return _Metadata.deriveBindingModels(bindingMap, existingModels, widgetId)
        }
}

function deriveActionModels(actionMap, existingModels, widgetId) {
    with (_win) {
        return _Metadata.deriveActionModels(actionMap, existingModels, widgetId)
        }
}

function rebuildBindingsFromModels(bindingModels, fallbackBindings) {
    with (_win) {
        return _Metadata.rebuildBindingsFromModels(bindingModels, fallbackBindings)
        }
}

function rebuildActionsFromModels(actionModels, fallbackActions) {
    with (_win) {
        return _Metadata.rebuildActionsFromModels(actionModels, fallbackActions)
        }
}

function findItemById(nodeId) {
    with (_win) {
        if (!canvasItemsLayerRef) return null
        for (var i = 0; i < canvasItemsLayerRef.children.length; ++i) {
            var child = canvasItemsLayerRef.children[i]
            if (child.nodeId === nodeId) return child
        }
        return null
        }
}

function _pushUndoEntry(entry) {
    with (_win) {
        _undoStack.push(entry)
        _redoStack = []
        }
}

function _undoPropertyEdit() {
    with (_win) {
        if (_undoStack.length === 0) return
        var entry = _undoStack.pop()
        _redoStack.push(entry)
        var item = findItemById(entry.nodeId)
        if (!item) return
        if (entry.type === "metadataProperty") {
            if (!item.nodeData.properties) item.nodeData.properties = {}
            item.nodeData.properties[entry.fieldName] = entry.oldValue
        } else if (entry.type === "label") {
            item.nodeLabel = entry.oldLabel
        }
        item.syncLayer()
        saveCurrentPageState()
        projectDirty = true
        }
}

function _redoPropertyEdit() {
    with (_win) {
        if (_redoStack.length === 0) return
        var entry = _redoStack.pop()
        _undoStack.push(entry)
        var item = findItemById(entry.nodeId)
        if (!item) return
        if (entry.type === "metadataProperty") {
            if (!item.nodeData.properties) item.nodeData.properties = {}
            item.nodeData.properties[entry.fieldName] = entry.newValue
        } else if (entry.type === "label") {
            item.nodeLabel = entry.newLabel
        }
        item.syncLayer()
        saveCurrentPageState()
        projectDirty = true
        }
}

function toggleDesignerMode() {
    with (_win) {
        if (modeOnline) {
            _mqtt.disconnectFromBroker()
            statusMessage = "Disconnected from MQTT broker"
        } else {
            if (_mqtt.brokerUri.length === 0) {
                _mqtt.brokerUri = "tcp://localhost:1883"
            }
            _mqtt.connectToBroker()
            statusMessage = "Connecting to " + _mqtt.brokerUri + "..."
        }
        _redoStack = []
        }
}

function selectedMetadataPropertyValue(fieldName, defaultValue) {
    with (_win) {
        if (!selectedItem) {
            return defaultValue
        }
        var properties = selectedItem.nodeData && selectedItem.nodeData.properties ? selectedItem.nodeData.properties : ({})
        if (properties[fieldName] !== undefined) {
            return properties[fieldName]
        }
        return defaultValue
        }
}

function updateSelectedMetadataProperty(fieldName, fieldType, rawValue, fallbackValue) {
    with (_win) {
        if (!selectedItem) {
            return
        }

        if (!selectedItem.nodeData.properties) {
            selectedItem.nodeData.properties = {}
        }

        // Capture old value for undo before modifying
        var oldValue = selectedItem.nodeData.properties[fieldName]

        var nextValue = rawValue
        if (fieldType === "bool") {
            nextValue = Boolean(rawValue)
        } else if (fieldType === "int") {
            nextValue = parseWholeNumber(String(rawValue), fallbackValue !== undefined ? fallbackValue : 0)
        } else if (fieldType === "number" || fieldType === "double") {
            var parsedFloat = parseFloat(String(rawValue))
            nextValue = isNaN(parsedFloat) ? (fallbackValue !== undefined ? fallbackValue : 0) : parsedFloat
        } else if (fieldType === "array") {
            try {
                nextValue = JSON.parse(String(rawValue))
                if (!Array.isArray(nextValue)) {
                    nextValue = fallbackValue !== undefined ? fallbackValue : []
                }
            } catch (error) {
                nextValue = fallbackValue !== undefined ? fallbackValue : []
            }
        } else if (fieldType && String(fieldType).indexOf("choice:") === 0) {
            nextValue = String(rawValue)
        } else {
            nextValue = String(rawValue)
        }

        selectedItem.nodeData.properties[fieldName] = nextValue
        selectedItem.syncLayer()
        projectDirty = true
        saveCurrentPageState()
        _pushUndoEntry({
            type: "metadataProperty",
            nodeId: selectedItem.nodeId,
            fieldName: fieldName,
            oldValue: oldValue,
            newValue: nextValue
        })
        statusMessage = "已更新元数据字段 " + metadataFieldLabel(fieldName)
        }
}

function applyInspectorBinding() {
    with (_win) {
        if (!selectedItem || inspectorBindingProperty.length === 0 || inspectorBindingTag.length === 0) {
            return
        }

        if (!selectedItem.nodeData.bindings) {
            selectedItem.nodeData.bindings = {}
        }

        selectedItem.nodeData.bindings[inspectorBindingProperty] = {
            tag: inspectorBindingTag,
            sourcePath: inspectorBindingSourcePath,
            fallbackValue: inspectorBindingFallback,
            valueType: metadataBindableValueType(selectedComponentMetadata, inspectorBindingProperty),
            transformExpression: inspectorBindingTransformExpression,
            enabled: inspectorBindingEnabled
        }
        selectedItem.nodeData.bindingModels = deriveBindingModels(selectedItem.nodeData.bindings, selectedItem.nodeData.bindingModels || [], selectedItem.nodeId)
        selectedItem.syncLayer()
        projectDirty = true
        saveCurrentPageState()
        statusMessage = "已应用绑定：" + metadataDisplayLabel(inspectorBindingProperty)
        }
}

function removeInspectorBinding(propertyName) {
    with (_win) {
        if (!selectedItem || !selectedItem.nodeData || !selectedItem.nodeData.bindings || !propertyName || !selectedItem.nodeData.bindings[propertyName]) {
            return
        }

        delete selectedItem.nodeData.bindings[propertyName]
        selectedItem.nodeData.bindingModels = deriveBindingModels(selectedItem.nodeData.bindings, selectedItem.nodeData.bindingModels || [], selectedItem.nodeId)
        selectedItem.syncLayer()
        projectDirty = true
        saveCurrentPageState()
        clearInspectorBindingEditor()
        statusMessage = "已删除绑定：" + metadataDisplayLabel(propertyName)
        }
}

function applyInspectorAction() {
    with (_win) {
        if (!selectedItem || inspectorActionTrigger.length === 0 || inspectorActionType.length === 0) {
            return
        }

        if (!selectedItem.nodeData.actions) {
            selectedItem.nodeData.actions = {}
        }

        var actionSpec = {
            type: inspectorActionType
        }

        if (inspectorActionTarget.length > 0 && inspectorActionType !== "switchPage") {
            actionSpec.targetId = inspectorActionTarget
        }
        if (inspectorActionType === "setProperty" && inspectorActionProperty.length > 0) {
            actionSpec.property = inspectorActionProperty
        }
        if (inspectorActionType === "switchPage" && inspectorActionValue.length > 0) {
            actionSpec.pageId = inspectorActionValue
        } else if (inspectorActionType === "writeTag") {
            if (inspectorActionTarget.length > 0) {
                actionSpec.tag = inspectorActionTarget
            }
            if (inspectorActionValue.length > 0) {
                actionSpec.value = normalizeInspectorActionValue(inspectorActionValue)
            }
        } else if (inspectorActionValue.length > 0) {
            actionSpec.value = normalizeInspectorActionValue(inspectorActionValue)
        }

        selectedItem.nodeData.actions[inspectorActionTrigger] = actionSpec
        selectedItem.nodeData.actionModels = deriveActionModels(selectedItem.nodeData.actions, selectedItem.nodeData.actionModels || [], selectedItem.nodeId)
        selectedItem.syncLayer()
        projectDirty = true
        saveCurrentPageState()
        statusMessage = "已应用动作：" + inspectorActionTrigger
        }
}

function removeInspectorAction(triggerName) {
    with (_win) {
        if (!selectedItem || !selectedItem.nodeData || !selectedItem.nodeData.actions || !triggerName || !selectedItem.nodeData.actions[triggerName]) {
            return
        }

        delete selectedItem.nodeData.actions[triggerName]
        selectedItem.nodeData.actionModels = deriveActionModels(selectedItem.nodeData.actions, selectedItem.nodeData.actionModels || [], selectedItem.nodeId)
        selectedItem.syncLayer()
        projectDirty = true
        saveCurrentPageState()
        clearInspectorActionEditor()
        statusMessage = "已删除动作：" + triggerName
        }
}

function applyAutomationBinding(bindingProperty, bindingTag, bindingSourcePath) {
    with (_win) {
        if (!selectedItem || bindingProperty.length === 0 || bindingTag.length === 0) {
            return
        }

        if (!selectedItem.nodeData.bindings) {
            selectedItem.nodeData.bindings = {}
        }

        selectedItem.nodeData.bindings[bindingProperty] = {
            tag: bindingTag,
            sourcePath: bindingSourcePath && bindingSourcePath.length > 0 ? bindingSourcePath : "value",
            valueType: metadataBindableValueType(projectDocumentControllerRef.componentMetadataFor(selectedItem.nodeKind), bindingProperty)
        }
        selectedItem.nodeData.bindingModels = deriveBindingModels(selectedItem.nodeData.bindings, selectedItem.nodeData.bindingModels || [], selectedItem.nodeId)
        selectedItem.syncLayer()
        projectDirty = true
        saveCurrentPageState()
        statusMessage = "Automation binding applied to " + bindingProperty
        }
}

function applyAutomationAction(actionTrigger, actionType, actionTarget, actionProperty, actionValue) {
    with (_win) {
        if (!selectedItem || actionTrigger.length === 0 || actionType.length === 0) {
            return
        }

        if (!selectedItem.nodeData.actions) {
            selectedItem.nodeData.actions = {}
        }

        var actionSpec = {
            type: actionType
        }
        if (actionTarget.length > 0) {
            actionSpec.targetId = actionTarget
        }
        if (actionProperty.length > 0) {
            actionSpec.property = actionProperty
        }
        if (actionValue !== undefined && String(actionValue).length > 0) {
            actionSpec.value = actionValue
        }

        selectedItem.nodeData.actions[actionTrigger] = actionSpec
        selectedItem.nodeData.actionModels = deriveActionModels(selectedItem.nodeData.actions, selectedItem.nodeData.actionModels || [], selectedItem.nodeId)
        selectedItem.syncLayer()
        projectDirty = true
        saveCurrentPageState()
        statusMessage = "Automation action applied to " + actionTrigger
        }
}

function normalizeFilePath(fileUrl) {
    with (_win) {
        return _ProjectIO.normalizeFilePath(fileUrl)
        }
}

function projectDocumentFromPages(pageList) {
    with (_win) {
        return _ProjectIO.projectDocumentModel(pageList, projectDocumentContext())
        }
}

function syncProjectDocumentFromPages(pageList) {
    with (_win) {
        currentProjectDocument = projectDocumentFromPages(pageList)
        }
}

function currentProjectPages() {
    with (_win) {
        if (currentProjectDocument && currentProjectDocument.project && currentProjectDocument.project.pages) {
            return currentProjectDocument.project.pages
        }
        return []
        }
}

function collectComponents() {
    with (_win) {
        var components = []
        for (var i = 0; i < canvasItemsLayerRef.children.length; ++i) {
            var child = canvasItemsLayerRef.children[i]
            if (!child.nodeId) {
                continue
            }
            var widgetData = cloneData(child.nodeData || {})
            widgetData.id = child.nodeId
            widgetData.type = child.nodeKind
            widgetData.x = Math.round(child.x)
            widgetData.y = Math.round(child.y)
            widgetData.width = Math.round(child.width)
            widgetData.height = Math.round(child.height)
            widgetData.zIndex = child.nodeZIndex
            widgetData.locked = child.nodeLocked
            widgetData.visible = child.nodeVisible
            var nextProperties = Object.assign({}, widgetData.properties || {})
            setWidgetDisplayLabel({ properties: nextProperties }, child.nodeLabel)
            widgetData.properties = nextProperties
            widgetData.bindings = widgetData.bindings || {}
            widgetData.actions = widgetData.actions || {}
            widgetData.bindingModels = deriveBindingModels(widgetData.bindings, widgetData.bindingModels || [], widgetData.id)
            widgetData.actionModels = deriveActionModels(widgetData.actions, widgetData.actionModels || [], widgetData.id)
            components.push(widgetData)
        }
        return components
        }
}

function saveCurrentPageState() {
    with (_win) {
        if (currentPageIndex < 0 || currentPageIndex >= pages.length) {
            return
        }

        var snapshot
        // Designer 旗舰画布（HyCanvasPanel）以 canvasWidgets 为单一事实源；
        // 直接序列化，字段名映射 canonical 文档格式（w/h→width/height、componentProperties→properties），
        // 与画布加载侧 mapItems 的解析契约对称，闭合「拖放→保存→重开」。
        // typeof 守卫：测试桩/_win 可能未声明 canvasWidgetModel，直接访问会 ReferenceError，
        // 故先 typeof 判定再决定走新路径还是回退 collectComponents（旧画布/桩）。
        if (typeof canvasWidgetModel !== "undefined" && canvasWidgetModel
                && canvasWidgetModel.length) {
            snapshot = []
            for (var ci = 0; ci < canvasWidgetModel.length; ++ci) {
                var w = canvasWidgetModel[ci]
                var props = {}
                var cp = w.componentProperties
                if (cp && typeof cp === "object") {
                    for (var pk in cp) { props[pk] = cp[pk] }
                }
                snapshot.push({
                    id: w.id,
                    type: w.type || "IndustrialMetricCard",
                    label: w.label || "",
                    x: Math.round(w.x || 0),
                    y: Math.round(w.y || 0),
                    width: Math.round(w.w || 0),
                    height: Math.round(w.h || 0),
                    color: w.color || "#FFFFFF",
                    fromAssetCatalog: !!w.fromAssetCatalog,
                    designerEntryUri: w.designerEntryUri || "",
                    runtimeEntryUri: w.runtimeEntryUri || "",
                    componentType: w.componentType || (w.type || ""),
                    assetId: w.assetId || "",
                    sourceVersion: w.sourceVersion || "",
                    inherit: w.inherit !== false,
                    properties: props,
                    bindingModels: (w.bindingModels || [])
                })
            }
        } else {
            snapshot = collectComponents()
        }
        var nextPages = pages.slice()
        var currentPage = Object.assign({}, nextPages[currentPageIndex])
        currentPage.items = snapshot
        nextPages[currentPageIndex] = currentPage
        pages = nextPages
        syncProjectDocumentFromPages(nextPages)
        }
}

function loadComponents(components) {
    with (_win) {
        while (canvasItemsLayerRef.children.length > 0) {
            canvasItemsLayerRef.children[0].destroy()
        }
        layerModel.clear()
        selectedItem = null

        for (var i = 0; i < components.length; ++i) {
            var component = components[i]
            var nodeFill = component.properties && component.properties.fillColor ? component.properties.fillColor : "#36a2eb"
            if (!(component.properties && component.properties.fillColor)) {
                for (var j = 0; j < libraryModel.count; ++j) {
                    var libraryEntry = libraryModel.get(j)
                    if (libraryEntry.kind === component.type) {
                        nodeFill = libraryEntry.fill
                        break
                    }
                }
            }
            var componentKind = component.type || "Indicator"
            var meta = resolveComponentMetadata(componentKind)
            var useRealRenderer = (meta && meta.runtimeEntry && String(meta.runtimeEntry).length > 0)

            var item = useRealRenderer
                ? realWidgetComponent.createObject(canvasItemsLayerRef, {
                    "nodeId": component.id || ("widget-" + nextComponentIndex),
                    "nodeLabel": widgetDisplayLabel(component, "Component"),
                    "nodeKind": componentKind,
                    "nodeFill": nodeFill,
                    "nodeZIndex": component.zIndex !== undefined ? component.zIndex : i,
                    "nodeLocked": component.locked === true,
                    "nodeVisible": component.visible !== false,
                    "nodeData": Object.assign({}, component, {
                        bindings: rebuildBindingsFromModels(component.bindingModels || [], component.bindings || {}),
                        actions: rebuildActionsFromModels(component.actionModels || [], component.actions || {})
                    }),
                    "x": component.x || 0,
                    "y": component.y || 0,
                    "width": component.width || 140,
                    "height": component.height || 92,
                    "componentMetadata": meta,
                    "componentProperties": component.properties || {}
                })
                : canvasNodeComponent.createObject(canvasItemsLayerRef, {
                    "nodeId": component.id || ("widget-" + nextComponentIndex),
                    "nodeLabel": widgetDisplayLabel(component, "Component"),
                    "nodeKind": componentKind,
                    "nodeFill": nodeFill,
                    "nodeZIndex": component.zIndex !== undefined ? component.zIndex : i,
                    "nodeLocked": component.locked === true,
                    "nodeVisible": component.visible !== false,
                    "nodeData": Object.assign({}, component, {
                        bindings: rebuildBindingsFromModels(component.bindingModels || [], component.bindings || {}),
                        actions: rebuildActionsFromModels(component.actionModels || [], component.actions || {})
                    }),
                    "x": component.x || 0,
                    "y": component.y || 0,
                    "width": component.width || 140,
                    "height": component.height || 92
                })
            if (!item) {
                continue
            }
            layerModel.append({
                "nodeId": item.nodeId,
                "title": item.nodeLabel,
                "kind": item.nodeKind,
                "xPos": Math.round(item.x),
                "yPos": Math.round(item.y),
                "zPos": item.nodeZIndex,
                "isLocked": item.nodeLocked,
                "isVisible": item.nodeVisible
            })
            nextComponentIndex += 1
        }

        normalizeZOrder()
        }
}

function addPage() {
    with (_win) {
        addPageFromTemplate(selectedTemplateKey)
        }
}

function addPageFromTemplate(templateKey) {
    with (_win) {
        saveCurrentPageState()
        var nextPages = pages.slice()
        var nextPage = makeDefaultPage(nextPages.length, templateKey)
        nextPage.items = templateStarterItems(templateKey)
        nextPages.push(nextPage)
        pages = nextPages
        syncPageModel()
        currentPageIndex = nextPages.length - 1
        rebuildLibraryModel()
        rebuildAssetModel()
        loadComponents(nextPage.items)
        fitCanvasToViewport()
        projectDirty = true
        statusMessage = "Added " + nextPage.title + " from " + templateLabel(templateKey)
        }
}

function removeCurrentPage() {
    with (_win) {
        if (pages.length <= 1) {
            statusMessage = "At least one page is required"
            return
        }

        var nextPages = pages.slice()
        nextPages.splice(currentPageIndex, 1)
        pages = nextPages
        syncPageModel()
        currentPageIndex = Math.max(0, currentPageIndex - 1)
        selectedTemplateKey = pages[currentPageIndex].templateType || "overview"
        rebuildLibraryModel()
        rebuildAssetModel()
        loadComponents(pages[currentPageIndex].items)
        fitCanvasToViewport()
        projectDirty = true
        statusMessage = "Removed current page"
        }
}

function switchPage(index) {
    with (_win) {
        if (index === currentPageIndex || index < 0 || index >= pages.length) {
            return
        }

        saveCurrentPageState()
        currentPageIndex = index
        selectedTemplateKey = pages[index].templateType || "overview"
        rebuildLibraryModel()
        rebuildAssetModel()
        loadComponents(pages[index].items)
        fitCanvasToViewport()
        statusMessage = "Switched to " + pages[index].title + " [" + templateLabel(pages[index].templateType || "overview") + "]"
        }
}

function buildProjectDocument() {
    with (_win) {
        saveCurrentPageState()
        syncProjectDocumentFromPages(pages)
        var doc = cloneData(currentProjectDocument)
        doc.metadata = doc.metadata || {}
        doc.metadata.author = currentProjectAuthor
        doc.metadata.version = currentProjectVersion
        doc.metadata.description = currentProjectDescription
        doc.metadata.created = currentProjectCreated
        doc.metadata.modified = currentProjectModified
        // #1222 Round-3 blocker 3：把权威 canonical content 与 Project 身份随
        // 保存文档回传 C++，使 canonical content 保持为真值、身份不丢失。
        if (canonicalContentCache && Object.keys(canonicalContentCache).length > 0) {
            doc.canonicalContent = cloneData(canonicalContentCache)
        }
        if (currentProjectId && currentProjectId.length > 0) {
            doc.project = doc.project || {}
            doc.project.projectId = currentProjectId
        }
        return doc
        }
}

function saveProject() {
    with (_win) {
        if (currentProjectFile.length > 0) {
            saveProjectToPath(currentProjectFile)
        } else {
            saveProjectDialog.open()
        }
        }
}

function saveProjectAs() {
    with (_win) {
        saveProjectDialog.open()
        }
}

function saveProjectToPath(fileUrl) {
    with (_win) {
        var filePath = normalizeFilePath(fileUrl)
        if (filePath.length === 0) {
            statusMessage = "Save cancelled"
            console.warn("Project save cancelled")
            return false
        }

        // Update modification timestamp before saving
        var now = new Date()
        currentProjectModified = now.toISOString().slice(0, 19).replace("T", " ")

        if (!projectDocumentControllerRef.saveProject(filePath, buildProjectDocument())) {
            messageDialog.text = projectDocumentControllerRef.lastError
            messageDialog.open()
            statusMessage = "Save failed"
            console.error("Project save failed", filePath, projectDocumentControllerRef.lastError)
            return false
        }

        currentProjectFile = filePath
        projectDirty = false
        statusMessage = "Saved to " + filePath
        console.log("Project saved", filePath)
        return true
        }
}

function exportProjectToPath(fileUrl) {
    with (_win) {
        var filePath = normalizeFilePath(fileUrl)
        if (filePath.length === 0) {
            statusMessage = "Export cancelled"
            return false
        }

        // ── Ensure .hyr extension ──
        if (!filePath.endsWith(".hyr") && !filePath.endsWith(".HYR")) {
            filePath = filePath + ".hyr"
        }

        // ── Build the full project document ──
        var doc = buildProjectDocument()

        // ── Collect referenced resources list for the package manifest ──
        var resources = collectReferencedResources(doc)
        if (resources.length > 0) {
            doc.metadata = doc.metadata || {}
            doc.metadata.referencedResources = resources
        }

        // ── Use the export-specific C++ bridge to add export metadata ──
        if (!projectDocumentControllerRef.exportProject(filePath, doc)) {
            messageDialog.text = projectDocumentControllerRef.lastError
            messageDialog.open()
            statusMessage = "Export failed"
            console.error("Project export failed", filePath, projectDocumentControllerRef.lastError)
            return false
        }

        statusMessage = "Exported delivery package to " + filePath
        console.log("Project exported", filePath)
        return true
        }
}

function collectReferencedResources(doc) {
    with (_win) {
        return _ProjectIO.collectReferencedResources(doc)
        }
}

function exportProject() {
    with (_win) {
        exportPackageDialog.open()
        }
}

function openProject() {
    with (_win) {
        openProjectDialog.open()
        }
}

function openProjectFromPath(fileUrl) {
    with (_win) {
        var filePath = normalizeFilePath(fileUrl)
        if (filePath.length === 0) {
            statusMessage = "Open cancelled"
            return
        }

        // #1222 Round-3 finding 1/2：ordinary open 走 **canonical gate**，
        // 不再直接 loadProject 暴露 legacy 内容。
        //   canonical 输入 -> 直接 canonical 可编辑；
        //   legacy 输入    -> 只呈现 legacy-migration-required（无工程内容、
        //                     无可编辑会话），由用户显式「转换并打开」。
        var document = projectDocumentControllerRef.openProjectCanonical(filePath)
        var state = projectDocumentControllerRef.persistenceState

        if (state === "recovery-required") {
            messageDialog.text = projectDocumentControllerRef.lastError.length > 0 ? projectDocumentControllerRef.lastError : "This project requires recovery before it can be opened."
            messageDialog.open()
            statusMessage = "Open blocked (recovery required)"
            return
        }

        if (state === "legacy-migration-required") {
            // 冻结 UX：先呈现迁移要求 + 转换并打开 / 取消；绝不自动迁移。
            pendingMigrationPath = filePath
            migrationDialog.text = "This project uses a legacy format. Convert it to the canonical format and open?"
            migrationDialog.open()
            statusMessage = "Legacy project requires conversion"
            return
        }

        if (state !== "canonical-opened") {
            messageDialog.text = projectDocumentControllerRef.lastError.length > 0 ? projectDocumentControllerRef.lastError : "The selected file is not a Huayan project."
            messageDialog.open()
            statusMessage = "Open failed"
            return
        }

        var projectData = document && document.project ? document.project : document
        if (!projectData.schemaVersion) {
            messageDialog.text = projectDocumentControllerRef.lastError.length > 0 ? projectDocumentControllerRef.lastError : "The selected file is not a Huayan project."
            messageDialog.open()
            statusMessage = "Open failed"
            return
        }

        // #1222 Round-5 P0-B/P0-C：与迁移成功路径共用**同一** canonical 状态安装器。
        installCanonicalProjectSession(filePath, document)
        }
}

// #1222 Round-5 P0-B/P0-C：**唯一** canonical 会话安装器。
//
// ordinary canonical open 与迁移成功路径此前各自复制一份装配代码，导致：
//   - ordinary open 安装 theme，`applyCanonicalDocument()` 不安装 ⇒ 行为分叉；
//   - 两条路径都未在 `syncProjectDocumentFromPages()` 之前种入
//     `currentProjectDocument`，而 `projectDocumentModel()` 会从**上一个**
//     `currentProjectDocument` 继承 dataSources/alarmRules/trendConfigs
//     ⇒ 首次打开丢失新工程事实、切换工程时复用前一工程事实；
//   - 两条路径都调用 `resetProject()`（含 `newProjectDialog.open()` 副作用）。
//
// 本函数是两者唯一权威：纯清除会话 → 种入本工程投影（含 represented
// dataSources/alarmRules/trendConfigs、projectId、canonical 缓存、presentation
// 事实与 theme）→ 再 resync 页面 → 最后刷新 currentProjectDocument。
function installCanonicalProjectSession(filePath, document) {
    with (_win) {
        var projectData = document && document.project ? document.project : document

        // 纯清除（无对话框副作用），确保不残留上一工程的权威状态。
        clearProjectSession()

        // #1222 Round-3 blocker 3：缓存权威 canonical content 与 Project 身份，
        // 使其跨编辑态存活并在保存时回写（防止真实事实与身份丢失）。
        canonicalContentCache = document && document.canonicalContent
            ? document.canonicalContent : ({})
        currentProjectId = projectData.projectId || ""

        currentProjectFile = filePath
        currentProjectName = projectData.name || "Untitled Project"
        currentProjectAuthor = projectData.author || ""
        currentProjectDescription = projectData.description || ""
        currentProjectCreated = projectData.createdAt || ""
        currentProjectModified = projectData.modifiedAt || ""
        currentProjectVersion = projectData.version || "1.0.0"
        setProjectTags(projectData.tags || [])

        // theme 必须在两条路径上一致安装（P0-C：此前迁移路径遗漏 theme）。
        if (projectData.theme && projectData.theme.designerTarget) {
            var idx = targetComboBox.find(projectData.theme.designerTarget)
            if (idx >= 0) {
                targetComboBox.currentIndex = idx
            }
        }
        if (projectData.theme && projectData.theme.designerThemeIndex !== undefined) {
            themeIndex = projectData.theme.designerThemeIndex
        }

        pages = projectData.pages && projectData.pages.length > 0 ? projectData.pages : [
            makeDefaultPage(0, "overview")
        ]
        for (var i = 0; i < pages.length; ++i) {
            if (!pages[i].templateType) {
                pages[i].templateType = "overview"
            }
        }
        syncPageModel()
        currentPageIndex = 0
        if (projectData.entryPageId) {
            for (var pageIndex = 0; pageIndex < pages.length; ++pageIndex) {
                if (pages[pageIndex].id === projectData.entryPageId) {
                    currentPageIndex = pageIndex
                    break
                }
            }
        }
        currentPageIndex = Math.min(currentPageIndex, pages.length - 1)
        selectedTemplateKey = pages[currentPageIndex].templateType || "overview"

        // P0-B：**先**种入本次打开的工程投影，再 resync 页面。
        // `projectDocumentModel()` 会从 currentProjectDocument 继承
        // dataSources/alarmRules/trendConfigs，若不先种入，就会继承上一工程
        // 或（首次打开时）为空 —— 前者是跨工程污染，后者是工程事实丢失。
        //
        // 关键：种入的必须是**本次打开的 canonical 工程事实**（`projectData`
        // 来自 canonical 文档投影），而不是由页面派生的空投影；否则
        // dataSources/alarmRules/trendConfigs 会在第一次 resync 时被擦成空。
        currentProjectDocument = {
            project: cloneData(projectData),
            metadata: document && document.metadata
                ? cloneData(document.metadata) : ({})
        }

        loadComponents(pages[currentPageIndex].items || [])
        fitCanvasToViewport()
        syncProjectDocumentFromPages(pages)

        projectDirty = false
        statusMessage = "Opened " + filePath
        }
}

// #1222 Round-3 finding 1/3：显式「转换并打开」。仅在用户确认后执行
// #960 转换 + 原子提交 + reopen/verify；成功后进入 canonical 可编辑态。
function confirmMigrationFromPath() {
    with (_win) {
        var filePath = pendingMigrationPath
        if (!filePath || filePath.length === 0) {
            statusMessage = "No pending migration"
            return
        }

        var verified = projectDocumentControllerRef.confirmLegacyMigration(
            filePath, currentProjectAuthor || "designer")
        var state = projectDocumentControllerRef.persistenceState

        if (state !== "canonical-opened") {
            // 转换失败/需恢复：不得进入可编辑态。
            messageDialog.text = projectDocumentControllerRef.lastError.length > 0 ? projectDocumentControllerRef.lastError : "Legacy conversion failed."
            messageDialog.open()
            statusMessage = "Conversion failed"
            pendingMigrationPath = ""
            return
        }

        // 转换 + 提交 + reopen/verify 成功：经同一 canonical 投影进入可编辑态。
        // #1222 Round-3 blocker 2：可编辑会话必须绑定返回的 **canonicalPath**，
        // 绝不绑定 legacy 源路径——否则后续 Save/Autosave 会覆盖 legacy 源。
        var canonicalPath = verified && verified.canonicalPath
            ? verified.canonicalPath : filePath
        pendingMigrationPath = ""
        applyCanonicalDocument(canonicalPath, verified)
    }
}

function cancelMigration() {
    with (_win) {
        pendingMigrationPath = ""
        statusMessage = "Conversion cancelled"
    }
}

// 把已验证的 canonical 文档装配到窗口状态。
// #1222 Round-5 P0-B/P0-C：迁移成功与 ordinary canonical open 现在共用
// **同一个** `installCanonicalProjectSession()`，因此两条路径的 theme、
// projectId、canonical 缓存、presentation 事实、data/monitoring 投影与
// 页面 resync 行为完全一致，且都不会弹出 New Project 对话框。
function applyCanonicalDocument(filePath, document) {
    with (_win) {
        installCanonicalProjectSession(filePath, document)
    }
}

function automationArgumentValue(flagName) {
    with (_win) {
        var args = Qt.application.arguments || []
        for (var i = 0; i < args.length - 1; ++i) {
            if (args[i] === flagName) {
                return args[i + 1]
            }
        }
        return ""
        }
}

function hasAutomationFlag(flagName) {
    with (_win) {
        var args = Qt.application.arguments || []
        return args.indexOf(flagName) >= 0
        }
}

function runAutomationScenarioIfRequested() {
    with (_win) {
        var savePath = _automation && _automation.savePath ? String(_automation.savePath) : automationArgumentValue("--automation-save")
        if (savePath.length === 0) {
            return
        }
        console.log("Automation scenario started", savePath)
        var templateKey = _automation && _automation.templateKey ? String(_automation.templateKey) : automationArgumentValue("--automation-template")
        var componentKind = _automation && _automation.componentKind ? String(_automation.componentKind) : automationArgumentValue("--automation-component")
        var fieldName = _automation && _automation.fieldName ? String(_automation.fieldName) : automationArgumentValue("--automation-field")
        var fieldValue = _automation && _automation.fieldValue ? _automation.fieldValue : automationArgumentValue("--automation-value")
        var bindingProperty = _automation && _automation.bindingProperty ? String(_automation.bindingProperty) : automationArgumentValue("--automation-binding-property")
        var bindingTag = _automation && _automation.bindingTag ? String(_automation.bindingTag) : automationArgumentValue("--automation-binding-tag")
        var bindingSourcePath = _automation && _automation.bindingSourcePath ? String(_automation.bindingSourcePath) : automationArgumentValue("--automation-binding-source-path")
        var actionTrigger = _automation && _automation.actionTrigger ? String(_automation.actionTrigger) : automationArgumentValue("--automation-action-trigger")
        var actionType = _automation && _automation.actionType ? String(_automation.actionType) : automationArgumentValue("--automation-action-type")
        var actionTarget = _automation && _automation.actionTarget ? String(_automation.actionTarget) : automationArgumentValue("--automation-action-target")
        var actionProperty = _automation && _automation.actionProperty ? String(_automation.actionProperty) : automationArgumentValue("--automation-action-property")
        var actionValue = _automation && _automation.actionValue ? _automation.actionValue : automationArgumentValue("--automation-action-value")

        if (templateKey.length > 0) {
            applyTemplateToCurrentPage(templateKey)
        }

        if (componentKind.length > 0) {
            for (var i = 0; i < libraryModel.count; ++i) {
                var entry = libraryModel.get(i)
                if (entry.kind === componentKind) {
                    selectLibraryEntry(entry.kind, entry.label, entry.fill, entry.category, entry.detail, entry.sourceType, entry.assetFile || "")
                    break
                }
            }
            insertSelectedLibraryItem()
        }

        if (fieldName.length > 0 && selectedItem) {
            var metadata = projectDocumentControllerRef.componentMetadataFor(selectedItem.nodeKind)
            var editable = metadata && metadata.editableProperties ? metadata.editableProperties : ({})
            var fieldType = editable[fieldName] ? String(editable[fieldName]) : "string"
            updateSelectedMetadataProperty(fieldName, fieldType, fieldValue, undefined)
        }

        if (bindingProperty.length > 0 && bindingTag.length > 0) {
            applyAutomationBinding(bindingProperty, bindingTag, bindingSourcePath)
        }

        if (actionTrigger.length > 0 && actionType.length > 0) {
            applyAutomationAction(actionTrigger, actionType, actionTarget, actionProperty, actionValue)
        }

        var saveSucceeded = saveProjectToPath(savePath)
        console.log("Automation scenario finished", saveSucceeded)
        Qt.quit()
        }
}

function exportProjectSnapshot() {
    with (_win) {
        messageDialog.text = JSON.stringify(buildProjectDocument(), null, 2)
        messageDialog.open()
        statusMessage = "Project snapshot generated"
        }
}

function metadataFieldGroupLabel(groupKey) {
    with (_win) {
        return _Metadata.metadataFieldGroupLabel(groupKey)
        }
}

function metadataFieldLabel(fieldName) {
    with (_win) {
        return _Metadata.metadataFieldLabel(fieldName)
        }
}

function metadataDisplayLabel(fieldName) {
    with (_win) {
        return _Metadata.metadataDisplayLabel(fieldName)
        }
}

// ── T6-1 迁移：原 HyDesignerWindow.qml 内的 HyNewProjectDialog / Mqtt Connections 处理器 ──

function applyNewProjectCreated(win, name, author, description, version, templateKey) {
    // #1222 Round-5 P0-A：New Project 用户动作必须清除 canonical 会话权威，
    // 否则新建工程会继承上一个已打开工程的 id / content / data / monitoring。
    win.currentProjectDocument = ({})
    win.canonicalContentCache = ({})
    win.currentProjectId = ""
    win.currentProjectName = name
    win.currentProjectAuthor = author
    win.currentProjectDescription = description
    win.currentProjectVersion = version
    var now = new Date()
    var dateStr = now.toISOString().slice(0, 19).replace("T", " ")
    win.currentProjectCreated = dateStr
    win.currentProjectModified = dateStr
    win.pages = [makeDefaultPage(0, templateKey || "overview")]
    win.syncPageModel()
    win.currentPageIndex = 0
    win.selectedTemplateKey = templateKey || "overview"
    win.rebuildLibraryModel()
    win.rebuildAssetModel()
    win.loadComponents(win.pages[0].items)
    win.fitCanvasToViewport()
    if (win.designerState === "welcome" || win.designerState === "overview") {
        win.designerState = "editor"
    }
    win.projectDirty = true
    win.statusMessage = "Created project: " + name
    Qt.callLater(function() { win.saveProjectAs() })
}

function applyNewProjectRejected(win) {
    if (win.pages.length === 0) {
        win.pages = [makeDefaultPage(0, "overview")]
        win.syncPageModel()
        win.currentPageIndex = 0
        win.selectedTemplateKey = "overview"
        win.rebuildLibraryModel()
        win.rebuildAssetModel()
        win.loadComponents(win.pages[0].items)
        win.fitCanvasToViewport()
        if (win.designerState === "welcome" || win.designerState === "overview") {
            win.designerState = "editor"
        }
    }
}

function onMqttConnectionStateChanged(win, MqttConnectionManager, OnlineConfigManager, mainStack, onlineEditorPage, editorPage) {
    var wasOnline = win.modeOnline
    win.modeOnline = (MqttConnectionManager.connectionState === 2)
    if (win.modeOnline !== wasOnline && win.designerState !== "welcome" && win.designerState !== "overview") {
        mainStack.replace(win.modeOnline ? onlineEditorPage : editorPage)
    }
    if (win.modeOnline) {
        win.statusMessage = "Online mode — connected to " + MqttConnectionManager.brokerUri
        OnlineConfigManager.scanRuntimes()
    } else if (MqttConnectionManager.connectionState === 0) {
        win.statusMessage = "Offline mode — disconnected from MQTT broker"
    }
}

function onMqttBrokerReachableChanged(win, MqttConnectionManager) {
    if (MqttConnectionManager.brokerReachable && MqttConnectionManager.connectionState === 0) {
        win.statusMessage = "MQTT broker reachable — ready to connect"
    }
}

function onMqttError(win, msg) {
    win.statusMessage = "MQTT error: " + msg
}

function onDesignerStateChanged(win, mainStack, welcomePage, overviewPage, onlineEditorPage, editorPage) {
    if (win.designerState === "welcome") {
        mainStack.replace(welcomePage)
    } else if (win.designerState === "overview") {
        mainStack.replace(overviewPage)
    } else {
        mainStack.replace(win.modeOnline ? onlineEditorPage : editorPage)
    }
}

function onUndo(win) {
    if (win.activeSidebarSection === "fbEditor" && typeof win.fbCanvasController !== "undefined" && win.fbCanvasController) {
        win.fbCanvasController.undo()
    } else {
        win._undoPropertyEdit()
    }
}

function onRedo(win) {
    if (win.activeSidebarSection === "fbEditor" && typeof win.fbCanvasController !== "undefined" && win.fbCanvasController) {
        win.fbCanvasController.redo()
    } else {
        win._redoPropertyEdit()
    }
}
