pragma ComponentBehavior: Bound

import QtQuick

Item {
    id: root

    property var bindings: ({})
    property var dataSource: null
    signal bindingUpdated(string tagPath, var value)

    function registerBinding(tagPath, component, property) {
        bindings[tagPath] = { component: component, property: property }
    }

    function updateValue(tagPath, newValue) {
        if (bindings[tagPath]) {
            var b = bindings[tagPath]
            b.component[b.property] = transformValue(tagPath, newValue)
            bindingUpdated(tagPath, newValue)
        }
    }

    function transformValue(tagPath, rawValue) {
        // Simple pass-through in prototype; extend with unit conversion later
        return rawValue
    }

    function clear() {
        bindings = {}
    }
}