.pragma library

function resolveTemplateKey(pageData) {
    const templateType = pageData && pageData.templateType ? pageData.templateType : ""
    const pageId = pageData && pageData.id ? pageData.id : ""

    if (templateType === "video-p0" || pageId === "video-p0-page") {
        return "video-p0"
    }
    if (templateType === "overview-p0" || pageId === "overview-p0-page") {
        return "overview-p0"
    }
    if (templateType === "overview" || pageId === "overview-page") {
        return "overview"
    }
    if (templateType === "video" || pageId === "video-page") {
        return "video"
    }
    if (templateType === "detail" || pageId === "detail-page") {
        return "detail"
    }
    if (templateType === "process-p0" || templateType === "process" || pageId === "process-page") {
        return "process"
    }

    return "process"
}
