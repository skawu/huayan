pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

Rectangle {
    id:root
    color:HyTokens.surfacePanel
    border.color:HyTokens.borderSubtle
    property bool showEmpty:false
    property var rows:[]
    property string searchText:""
    property string typeFilter:""
    property string selectedPointId:""
    property var connectionRows:[]
    readonly property string selectedPointName:{
        const row=root.mappedRows.find(function(r){return r.pointId===root.selectedPointId})
        return row?row.name:""
    }
    signal pointSelected(string pointId)
    readonly property var mappedRows:(root.rows||[]).map(function(t){
        const id=String(t.id||"")
        const count=id?root.connectionRows.filter(function(c){return String((c.source||{}).pointId||"")===id}).length:0
        return {pointId:id,name:String(t.name||"未命名点位"),desc:String(t.description||""),ptype:String(t.dataType||"未配置"),unit:String(t.unit||""),memberCount:count}
    }).filter(function(r){
        const q=root.searchText.trim().toLowerCase()
        return (!root.typeFilter||r.ptype===root.typeFilter)
            && (!q||[r.name,r.desc,r.unit].some(function(v){return v.toLowerCase().indexOf(q)>=0}))
    })
    readonly property bool noRows:root.showEmpty||root.mappedRows.length===0
    readonly property bool compact:root.width<=640
    function colWidth(key) {
        const flex=Math.max(0,pointList.width-16-260)
        return key==="name"?flex*0.48:key==="desc"?flex*0.52:key==="type"?92:key==="unit"?72:96
    }
    function focusPoint(id) {
        id=String(id||"")
        if(!id){root.selectedPointId="";pointList.currentIndex=-1;return true}
        const matches=root.mappedRows.filter(function(r){return r.pointId===id})
        if(matches.length!==1)return false
        const index=root.mappedRows.findIndex(function(r){return r.pointId===id})
        root.selectedPointId=id
        pointList.currentIndex=index
        pointList.positionViewAtIndex(index,ListView.Contain)
        return true
    }
    onMappedRowsChanged: {
        if(root.selectedPointId&&!root.mappedRows.some(function(r){return r.pointId===root.selectedPointId}))
            root.pointSelected("")
    }
    ColumnLayout {
        anchors.fill:parent; anchors.margins:1; spacing:0
        Row {
            Layout.fillWidth:true; Layout.leftMargin:8; Layout.preferredHeight:32; visible:!root.compact
            Cell { width:root.colWidth("name"); height:32; text:"点位名称"; heading:true }
            Cell { width:root.colWidth("type"); height:32; text:"数据类型"; heading:true }
            Cell { width:root.colWidth("unit"); height:32; text:"单位"; heading:true }
            Cell { width:root.colWidth("desc"); height:32; text:"描述"; heading:true }
            Cell { width:root.colWidth("member"); height:32; text:"成员连接数"; heading:true }
        }
        Cell {Layout.fillWidth:true; Layout.preferredHeight:32; visible:root.compact; text:"点位 / 类型 / 单位"; heading:true}
        ListView {
            id:pointList
            objectName:"engineeringPointList"
            Layout.fillWidth:true; Layout.fillHeight:true; clip:true
            model:root.showEmpty?[]:root.mappedRows
            currentIndex:-1
            ScrollBar.vertical:ScrollBar{}
            delegate:ItemDelegate {
                id:pr
                required property var modelData
                required property int index
                objectName:"engineeringPointRow"
                width:ListView.view.width; height:root.compact?52:36
                leftPadding:8;rightPadding:8;topPadding:0;bottomPadding:0
                highlighted:root.selectedPointId.length>0&&root.selectedPointId===modelData.pointId
                onClicked:root.pointSelected(modelData.pointId)
                background:Rectangle {color:pr.highlighted?HyTokens.selectionBackground:pr.hovered||pr.index%2?HyTokens.surfacePanelAlt:HyTokens.surfacePanel; border.color:pr.activeFocus?HyTokens.brandPrimary:"transparent"}
                contentItem:Item {
                    Row {
                        anchors.fill:parent; visible:!root.compact
                        Cell {width:root.colWidth("name"); height:parent.height; text:pr.modelData.name+(pr.modelData.pointId?"":"（无稳定身份）"); chosen:pr.highlighted}
                        Cell {width:root.colWidth("type"); height:parent.height; text:pr.modelData.ptype; chosen:pr.highlighted}
                        Cell {width:root.colWidth("unit"); height:parent.height; text:pr.modelData.unit||"—"; chosen:pr.highlighted}
                        Cell {width:root.colWidth("desc"); height:parent.height; text:pr.modelData.desc||"—"; chosen:pr.highlighted}
                        Cell {width:root.colWidth("member"); height:parent.height; text:pr.modelData.pointId?String(pr.modelData.memberCount):"未核"; chosen:pr.highlighted}
                    }
                    Column {
                        anchors.fill:parent; anchors.topMargin:5; spacing:2; visible:root.compact
                        Cell {width:parent.width;height:20;text:pr.modelData.name+(pr.modelData.pointId?"":"（无稳定身份）");chosen:pr.highlighted}
                        Cell {width:parent.width;height:20;text:pr.modelData.ptype+" · "+(pr.modelData.unit||"无单位")+" · "+(pr.modelData.pointId?String(pr.modelData.memberCount)+"条成员连接":"身份未核");chosen:pr.highlighted}
                    }
                }
            }
            Label {anchors.centerIn:parent; visible:root.noRows; text:root.searchText||root.typeFilter?"未找到匹配点位":"暂无点位定义"; color:HyTokens.textSecondary; font.pixelSize:HyTokens.fontSizeBody}
        }
    }
    component Cell:Text {
        property bool heading:false
        property bool chosen:false
        color:HyTokens.selectedForeground(chosen,heading?HyTokens.textSecondary:HyTokens.textPrimary)
        font.bold:heading; font.pixelSize:HyTokens.fontSizeBody; font.family:HyTokens.fontFamily
        elide:Text.ElideRight; verticalAlignment:Text.AlignVCenter; leftPadding:4
    }
}
