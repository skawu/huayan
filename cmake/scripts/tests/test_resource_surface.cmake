# TD-05 / #2717（裁定 D4=b）与 TD-14 WBS-08（裁定 D3=a）：**产品资源面**不得包含 non-production 面。
#
# 判定：
#   ① 产品 `resources.qrc` 不得再列出 legacy/prototype/已退役 QML；
#   ② 原型评审能力必须**仍然可用** —— 由原型专用资源 `apps/designer/qml/prototype_review.qrc` 提供
#      （能力保留 ≠ 进入产品）；
#   ③ 已退役文件不得重新出现（防"改了 QRC 但文件回来了"）。
#
# 用法：cmake -DHUAYAN_ROOT=<repo root> -P test_resource_surface.cmake

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "[FAIL] HUAYAN_ROOT 未定义（应为仓库根）")
endif()
get_filename_component(HUAYAN_ROOT "${HUAYAN_ROOT}" REALPATH)

file(READ "${HUAYAN_ROOT}/resources.qrc" _product_qrc)

set(_forbidden
    "designer/qml/app/HyDesignerWindow.qml"
    "designer/qml/app/HyPrototypeReviewApp.qml"
    "runtime/qml/dashboard/DashboardPage.qml")

set(_violations "")
foreach(_entry IN LISTS _forbidden)
    string(FIND "${_product_qrc}" "${_entry}" _pos)
    if(NOT _pos EQUAL -1)
        list(APPEND _violations "${_entry} 仍出现在产品 resources.qrc")
    endif()
endforeach()

# ② 原型能力仍由专用资源提供
set(_proto_qrc "${HUAYAN_ROOT}/apps/designer/qml/prototype_review.qrc")
if(NOT EXISTS "${_proto_qrc}")
    list(APPEND _violations "缺少原型专用资源 apps/designer/qml/prototype_review.qrc")
else()
    file(READ "${_proto_qrc}" _proto_content)
    string(FIND "${_proto_content}" "designer/qml/app/HyPrototypeReviewApp.qml" _proto_pos)
    if(_proto_pos EQUAL -1)
        list(APPEND _violations
            "原型专用资源未提供 HyPrototypeReviewApp.qml（原型评审能力会被破坏）")
    endif()
endif()

# ③ 已退役文件不得重新出现
if(EXISTS "${HUAYAN_ROOT}/apps/runtime/qml/dashboard/DashboardPage.qml")
    list(APPEND _violations
        "apps/runtime/qml/dashboard/DashboardPage.qml 仍存在（D3=a 已裁定退役）")
endif()

if(_violations)
    message(FATAL_ERROR
        "[FAIL] 产品资源面校验失败：\n  ${_violations}\n"
        "  口径：non-production 面不得进入产品 resources.qrc；原型能力由专用资源提供。")
endif()

message(NOTICE
    "[OK] 产品资源面校验通过：products resources.qrc 不含 legacy/prototype/已退役面；"
    "原型评审能力由专用资源提供。")
