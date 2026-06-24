.pragma library

function applyStarterItemsToHost(host, templateKey, templateAssetId, templateFactory) {
    if (!host || !host.pages || host.pages.length === 0 || !templateFactory)
        return false

    var firstPage = templateFactory.applyStarterItems(host.pages[0], templateKey, templateAssetId)
    if (!firstPage || !firstPage.items || firstPage.items.length === 0)
        return false

    var nextPages = host.pages.slice()
    nextPages[0] = firstPage
    host.pages = nextPages

    if (host.syncPageModel)
        host.syncPageModel()
    if (host.rebuildLibraryModel)
        host.rebuildLibraryModel()
    if (host.rebuildAssetModel)
        host.rebuildAssetModel()
    if (host.loadComponents)
        host.loadComponents(firstPage.items)
    if (host.fitCanvasToViewport)
        host.fitCanvasToViewport()
    return true
}

function createWithHost(host, request, templateFactory) {
    if (!host || !host.createNewProject || !request)
        return false

    host.createNewProject(request.name, request.author, request.description, request.version, request.templateKey)
    var applied = applyStarterItemsToHost(host, request.templateKey, request.templateAssetId, templateFactory)

    if (host.designerState === "welcome")
        host.designerState = "editor"
    host.projectDirty = true
    host.statusMessage = applied
            ? "Created asset project: " + request.name
            : "Created project: " + request.name
    return true
}
