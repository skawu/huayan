pragma ComponentBehavior: Bound

import QtQuick

QtObject {
    id: host

    property Item stageHost: null
    property var widgetCatalogRef: null
    property var widgetByIdRef: ({})
    property var runtimeWidgetsRef: []
    property var themeObject: null

    function mergePropertyMaps(baseMap, overrideMap) {
        const merged = ({})

        if (baseMap) {
            for (let baseKey in baseMap) {
                merged[baseKey] = baseMap[baseKey]
            }
        }

        if (overrideMap) {
            for (let overrideKey in overrideMap) {
                merged[overrideKey] = overrideMap[overrideKey]
            }
        }

        return merged
    }

    function applyPropertyMap(target, propertyMap) {
        if (!target || !propertyMap) {
            return
        }

        for (let key in propertyMap) {
            if (key === "provenance") continue
            try {
                target[key] = propertyMap[key]
            } catch (error) {
                console.warn("HyRuntimeComponentHost apply property failed", key, error)
            }
        }
    }

    function createRuntimeWidget(itemData) {
        if (!itemData || !host.stageHost) {
            return null
        }

        const catalog = host.widgetCatalogRef || null
        const componentMeta = catalog && catalog.componentMetadata ? catalog.componentMetadata(itemData.type) : ({})
        const meta = catalog && catalog.widgetMeta ? catalog.widgetMeta(itemData.type) : null
        const resolvedProperties = mergePropertyMaps(
            componentMeta && componentMeta.defaultProperties ? componentMeta.defaultProperties : null,
            itemData && itemData.properties ? itemData.properties : null
        )

        let widget = null

        if (componentMeta && componentMeta.runtimeEntry) {
            const component = Qt.createComponent("qrc:/" + componentMeta.runtimeEntry)
            if (component.status === Component.Ready) {
                widget = component.createObject(host.stageHost)
            } else {
                console.warn("HyRuntimeComponentHost failed to load runtimeEntry", componentMeta.runtimeEntry, component.errorString())
            }
        }

        if (!widget) {
            if (!meta || !meta.moduleUri || !meta.qmlTypeName) {
                console.warn("HyRuntimeComponentHost missing widget meta", itemData.type)
                return null
            }

            const qmlSource =
                "import QtQuick\n" +
                "import " + meta.moduleUri + "\n" +
                meta.qmlTypeName + " {}"

            widget = Qt.createQmlObject(qmlSource, host.stageHost, itemData.id || itemData.type)
        }

        const visual = widget as Item
        if (!visual) {
            if (widget) widget.destroy()
            console.warn("HyRuntimeComponentHost widget is not a visual Item", itemData.type)
            return null
        }
        visual.objectName = itemData.id || ""
        visual.x = itemData.x || 0
        visual.y = itemData.y || 0
        visual.z = itemData.zIndex !== undefined ? itemData.zIndex : 0
        visual.visible = itemData.visible !== false
        visual.width = itemData.width || (meta && meta.defaultWidth ? meta.defaultWidth : visual.width)
        visual.height = itemData.height || (meta && meta.defaultHeight ? meta.defaultHeight : visual.height)
        if ("theme" in visual && host.themeObject) {
            applyPropertyMap(visual, {theme: host.themeObject})
        }
        applyPropertyMap(visual, resolvedProperties)

        if (itemData.id) {
            host.widgetByIdRef[itemData.id] = visual
        }

        if (Array.isArray(host.runtimeWidgetsRef)) {
            host.runtimeWidgetsRef.push(visual)
        }

        return {
            widget: visual,
            componentMeta: componentMeta,
            widgetMeta: meta
        }
    }
}
