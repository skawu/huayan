pragma ComponentBehavior: Bound

import QtQuick

Item {
    id: root

    property var sceneInstance: null
    property var sceneContainer: null
    signal renderComplete()
    signal renderError(string msg)

    function render(instance, container) {
        sceneInstance = instance
        sceneContainer = container
        if (!instance || !instance.componentInstances) {
            renderError("No valid instance to render")
            return
        }
        renderComplete()
    }

    function clear() {
        if (sceneContainer) {
            var children = sceneContainer.children
            for (var i = children.length - 1; i >= 0; i--) {
                children[i].destroy()
            }
        }
        sceneInstance = null
    }
}