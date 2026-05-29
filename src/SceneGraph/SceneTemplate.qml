pragma ComponentBehavior: Bound

import QtQuick

Item {
    id: root

    property string sceneJsonPath: ""
    property var sceneData: null
    signal sceneLoaded(string sceneId)
    signal sceneError(string message)

    function loadScene(jsonPath) {
        sceneJsonPath = jsonPath
        var xhr = new XMLHttpRequest()
        xhr.open("GET", jsonPath)
        xhr.onreadystatechange = function() {
            if (xhr.readyState === XMLHttpRequest.DONE) {
                if (xhr.status === 0 || xhr.status === 200) {
                    try {
                        sceneData = JSON.parse(xhr.responseText)
                        validateAndEmit(sceneData)
                    } catch (e) {
                        sceneError("JSON parse error: " + e)
                    }
                } else {
                    sceneError("Failed to load: " + jsonPath)
                }
            }
        }
        xhr.send()
    }

    function validateAndEmit(data) {
        if (!data.id || !data.nodes || !data.sceneType) {
            sceneError("Invalid scene schema: missing id/nodes/sceneType")
            return
        }
        sceneLoaded(data.id)
    }
}