pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

// The canonical point workbench owns the real filter and create intent.
// Unsupported bulk import/delete are not deceptively clickable.
ColumnLayout {
    id: root
    property int pointCount: 0
    property string searchText: ""
    property string typeFilter: ""
    property var availableTypes: []
    property bool canCreate: false
    property bool canReturn: false
    signal newPointRequested()
    signal returnRequested()
    spacing: HyTokens.spaceSm
    RowLayout {
        Layout.fillWidth:true
        Label { Layout.fillWidth:true; text:"工程点位（"+root.pointCount+"）"; color:HyTokens.textPrimary; font.pixelSize:18; font.bold:true }
        Label { text:"设计期 · 无现场值"; color:HyTokens.textSecondary; font.pixelSize:HyTokens.fontSizeCaption }
    }
    Flow {
        Layout.fillWidth:true; Layout.preferredHeight:implicitHeight; spacing:6
        HyButton { objectName:"newEngineeringPointButton"; text:"新建点位"; enabled:root.canCreate; onClicked:root.newPointRequested() }
        TextField { objectName:"pointSearchField"; width:Math.min(220,parent.width); placeholderText:"搜索点位 / 描述 / 单位"; text:root.searchText; onTextEdited:root.searchText=text }
        ComboBox {
            objectName:"pointTypeFilter"
            width:Math.min(135,parent.width)
            model:[{key:"",name:"全部类型"}].concat(root.availableTypes.map(function(t){return {key:t,name:t}}))
            textRole:"name"; valueRole:"key"
            currentIndex:Math.max(0,model.findIndex(function(d){return d.key===root.typeFilter}))
            onActivated:function(i){root.typeFilter=model[i].key}
        }
        HyButton { objectName:"pointReturnDataWorkbenchButton"; text:"返回数据工位"; visible:root.canReturn; variant:"secondary"; onClicked:root.returnRequested() }
    }
}
