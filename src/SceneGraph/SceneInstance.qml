pragma ComponentBehavior: Bound

import QtQuick

Item {
    id: root

    property var sceneTemplate: null
    property var dataBindings: ({})
    property bool isActive: false
    property var componentInstances: []
    signal instanceReady()
    signal instanceError(string msg)

    function instantiate(template, container) {
        sceneTemplate = template
        if (!template || !template.nodes) {
            instanceError("No nodes to instantiate")
            return
        }
        // Simplified instantiation - container must handle node rendering
        componentInstances = template.nodes
        isActive = true
        instanceReady()
    }

    function destroy() {
        componentInstances = []
        isActive = false
    }
}