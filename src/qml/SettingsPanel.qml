import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: settingsPanel

    required property var historyModel
    required property var pluginManager

    property string activeTab: "general"
    property var configuringPlugin: null

    readonly property int preferredHeight: activeTab === "general" ? 356 : 460

    signal interacted()
    signal moveRequested(int dx, int dy)
    signal resetPositionRequested()

    function handleEscape() {
        if (configuringPlugin !== null) {
            configuringPlugin = null
            return true
        }
        return false
    }

    function resetSubViews() {
        configuringPlugin = null
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        // Top header: tabs or back bar when configuring a plugin
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            // Back button when configuring a specific plugin
            Rectangle {
                visible: settingsPanel.configuringPlugin !== null
                width: backLbl.implicitWidth + 18
                height: 28
                radius: 6
                color: backMouse.containsMouse ? "#3a3d42" : "#323438"
                border.width: 1
                border.color: "#44474e"

                Text {
                    id: backLbl
                    anchors.centerIn: parent
                    text: "← Back"
                    color: "#eceff4"
                    font.pixelSize: 12
                }

                MouseArea {
                    id: backMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: settingsPanel.configuringPlugin = null
                }
            }

            Text {
                visible: settingsPanel.configuringPlugin !== null
                text: settingsPanel.configuringPlugin ? settingsPanel.configuringPlugin.name : ""
                color: "#eceff4"
                font.pixelSize: 15
                font.weight: Font.Medium
                Layout.fillWidth: true
                elide: Text.ElideRight
            }

            // Tab buttons when not inside a plugin config view
            Repeater {
                model: settingsPanel.configuringPlugin === null ? [
                    { id: "general", label: "General" },
                    { id: "plugins", label: "Plugins (" + settingsPanel.pluginManager.plugins.length + ")" }
                ] : []
                delegate: Rectangle {
                    required property var modelData
                    readonly property bool selected: settingsPanel.activeTab === modelData.id
                    width: tabLbl.implicitWidth + 24
                    height: 30
                    radius: 6
                    color: selected ? "#4b6eaf" : (tabMouse.containsMouse ? "#3a3d42" : "#323438")
                    border.width: 1
                    border.color: selected ? "#6286c9" : "#44474e"

                    Text {
                        id: tabLbl
                        anchors.centerIn: parent
                        text: modelData.label
                        color: selected ? "#ffffff" : "#c5cad3"
                        font.pixelSize: 13
                        font.weight: selected ? Font.Medium : Font.Normal
                    }

                    MouseArea {
                        id: tabMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            settingsPanel.activeTab = modelData.id
                            if (modelData.id === "general") {
                                settingsPanel.interacted()
                            }
                        }
                    }
                }
            }

            Item {
                visible: settingsPanel.configuringPlugin === null
                Layout.fillWidth: true
            }
        }

        // General tab
        ColumnLayout {
            visible: settingsPanel.configuringPlugin === null && settingsPanel.activeTab === "general"
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 11

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Text {
                    text: "Default items when empty"
                    color: "#cfd4dc"
                    font.pixelSize: 15
                    Layout.fillWidth: true
                }

                Row {
                    spacing: 6
                    Repeater {
                        model: [
                            { label: "Most Often", value: "often" },
                            { label: "Most Recent", value: "recent" },
                            { label: "Off", value: "off" }
                        ]
                        delegate: Rectangle {
                            required property var modelData
                            readonly property bool selected: settingsPanel.historyModel.mode === modelData.value
                            width: modeLabel.implicitWidth + 20
                            height: 30
                            radius: 6
                            color: selected ? "#4b6eaf" : (modeMouse.containsMouse ? "#3a3d42" : "#323438")
                            border.width: 1
                            border.color: selected ? "#6286c9" : "#44474e"

                            Text {
                                id: modeLabel
                                anchors.centerIn: parent
                                text: modelData.label
                                color: selected ? "#ffffff" : "#c5cad3"
                                font.pixelSize: 13
                            }

                            MouseArea {
                                id: modeMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    settingsPanel.historyModel.mode = modelData.value
                                    settingsPanel.interacted()
                                }
                            }
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                opacity: settingsPanel.historyModel.mode === "off" ? 0.45 : 1.0

                Text {
                    text: "Number of default items"
                    color: "#cfd4dc"
                    font.pixelSize: 15
                    Layout.fillWidth: true
                }

                Row {
                    spacing: 8

                    Rectangle {
                        width: 30; height: 30; radius: 6
                        color: minusMouse.containsMouse ? "#3a3d42" : "#323438"
                        border.width: 1; border.color: "#44474e"
                        Text { anchors.centerIn: parent; text: "−"; color: "#eceff4"; font.pixelSize: 16 }
                        MouseArea {
                            id: minusMouse; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                            enabled: settingsPanel.historyModel.mode !== "off"
                            onClicked: { settingsPanel.historyModel.maxItems -= 1; settingsPanel.interacted() }
                        }
                    }

                    Text {
                        width: 36; height: 30
                        text: settingsPanel.historyModel.maxItems
                        color: "#eceff4"; font.pixelSize: 14
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }

                    Rectangle {
                        width: 30; height: 30; radius: 6
                        color: plusMouse.containsMouse ? "#3a3d42" : "#323438"
                        border.width: 1; border.color: "#44474e"
                        Text { anchors.centerIn: parent; text: "+"; color: "#eceff4"; font.pixelSize: 16 }
                        MouseArea {
                            id: plusMouse; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                            enabled: settingsPanel.historyModel.mode !== "off"
                            onClicked: { settingsPanel.historyModel.maxItems += 1; settingsPanel.interacted() }
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Text {
                    text: "Launcher width"
                    color: "#cfd4dc"
                    font.pixelSize: 15
                    Layout.fillWidth: true
                }

                Row {
                    spacing: 8

                    Rectangle {
                        width: 30; height: 30; radius: 6
                        color: wMinusMouse.containsMouse ? "#3a3d42" : "#323438"
                        border.width: 1; border.color: "#44474e"
                        Text { anchors.centerIn: parent; text: "−"; color: "#eceff4"; font.pixelSize: 16 }
                        MouseArea {
                            id: wMinusMouse; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                            onClicked: { settingsPanel.historyModel.launcherWidth -= 40; settingsPanel.interacted() }
                        }
                    }

                    Text {
                        width: 56; height: 30
                        text: settingsPanel.historyModel.launcherWidth + "px"
                        color: "#eceff4"; font.pixelSize: 14
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }

                    Rectangle {
                        width: 30; height: 30; radius: 6
                        color: wPlusMouse.containsMouse ? "#3a3d42" : "#323438"
                        border.width: 1; border.color: "#44474e"
                        Text { anchors.centerIn: parent; text: "+"; color: "#eceff4"; font.pixelSize: 16 }
                        MouseArea {
                            id: wPlusMouse; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                            onClicked: { settingsPanel.historyModel.launcherWidth += 40; settingsPanel.interacted() }
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Text {
                    text: "Max visible result rows"
                    color: "#cfd4dc"
                    font.pixelSize: 15
                    Layout.fillWidth: true
                }

                Row {
                    spacing: 8

                    Rectangle {
                        width: 30; height: 30; radius: 6
                        color: rMinusMouse.containsMouse ? "#3a3d42" : "#323438"
                        border.width: 1; border.color: "#44474e"
                        Text { anchors.centerIn: parent; text: "−"; color: "#eceff4"; font.pixelSize: 16 }
                        MouseArea {
                            id: rMinusMouse; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                            onClicked: { settingsPanel.historyModel.maxVisibleRows -= 1; settingsPanel.interacted() }
                        }
                    }

                    Text {
                        width: 36; height: 30
                        text: settingsPanel.historyModel.maxVisibleRows
                        color: "#eceff4"; font.pixelSize: 14
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }

                    Rectangle {
                        width: 30; height: 30; radius: 6
                        color: rPlusMouse.containsMouse ? "#3a3d42" : "#323438"
                        border.width: 1; border.color: "#44474e"
                        Text { anchors.centerIn: parent; text: "+"; color: "#eceff4"; font.pixelSize: 16 }
                        MouseArea {
                            id: rPlusMouse; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                            onClicked: { settingsPanel.historyModel.maxVisibleRows += 1; settingsPanel.interacted() }
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Text {
                    text: "Horizontal position"
                    color: "#cfd4dc"
                    font.pixelSize: 15
                    Layout.fillWidth: true
                }

                Row {
                    spacing: 8

                    Rectangle {
                        width: 30; height: 30; radius: 6
                        color: xLeftMouse.containsMouse ? "#3a3d42" : "#323438"
                        border.width: 1; border.color: "#44474e"
                        Text { anchors.centerIn: parent; text: "◀"; color: "#eceff4"; font.pixelSize: 12 }
                        MouseArea {
                            id: xLeftMouse; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                            onClicked: { settingsPanel.moveRequested(-40, 0); settingsPanel.interacted() }
                        }
                    }

                    Text {
                        width: 64; height: 30
                        text: settingsPanel.historyModel.posX < 0 ? "Centered" : settingsPanel.historyModel.posX + "px"
                        color: "#eceff4"; font.pixelSize: 13
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }

                    Rectangle {
                        width: 30; height: 30; radius: 6
                        color: xRightMouse.containsMouse ? "#3a3d42" : "#323438"
                        border.width: 1; border.color: "#44474e"
                        Text { anchors.centerIn: parent; text: "▶"; color: "#eceff4"; font.pixelSize: 12 }
                        MouseArea {
                            id: xRightMouse; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                            onClicked: { settingsPanel.moveRequested(40, 0); settingsPanel.interacted() }
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Text {
                    text: "Vertical position"
                    color: "#cfd4dc"
                    font.pixelSize: 15
                    Layout.fillWidth: true
                }

                Row {
                    spacing: 8

                    Rectangle {
                        width: 30; height: 30; radius: 6
                        color: yUpMouse.containsMouse ? "#3a3d42" : "#323438"
                        border.width: 1; border.color: "#44474e"
                        Text { anchors.centerIn: parent; text: "▲"; color: "#eceff4"; font.pixelSize: 12 }
                        MouseArea {
                            id: yUpMouse; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                            onClicked: { settingsPanel.moveRequested(0, -40); settingsPanel.interacted() }
                        }
                    }

                    Text {
                        width: 64; height: 30
                        text: settingsPanel.historyModel.posY + "px"
                        color: "#eceff4"; font.pixelSize: 13
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }

                    Rectangle {
                        width: 30; height: 30; radius: 6
                        color: yDownMouse.containsMouse ? "#3a3d42" : "#323438"
                        border.width: 1; border.color: "#44474e"
                        Text { anchors.centerIn: parent; text: "▼"; color: "#eceff4"; font.pixelSize: 12 }
                        MouseArea {
                            id: yDownMouse; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                            onClicked: { settingsPanel.moveRequested(0, 40); settingsPanel.interacted() }
                        }
                    }
                }
            }

            Item { Layout.fillHeight: true }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Text {
                    text: "Drag panel to move (snaps to center) · Drag right edge to resize"
                    color: "#7a808a"
                    font.pixelSize: 12
                    Layout.fillWidth: true
                }

                Rectangle {
                    width: resetLabel.implicitWidth + 20
                    height: 28
                    radius: 6
                    color: resetMouse.containsMouse ? "#3a3d42" : "#323438"
                    border.width: 1
                    border.color: "#44474e"

                    Text {
                        id: resetLabel
                        anchors.centerIn: parent
                        text: "Center Position"
                        color: "#c5cad3"
                        font.pixelSize: 12
                    }

                    MouseArea {
                        id: resetMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            settingsPanel.resetPositionRequested()
                            settingsPanel.interacted()
                        }
                    }
                }
            }
        }

        // Plugins tab
        Flickable {
            visible: settingsPanel.configuringPlugin === null && settingsPanel.activeTab === "plugins"
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentHeight: pluginsCol.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: ScrollBar {
                policy: parent.contentHeight > parent.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
                width: 6
                contentItem: Rectangle {
                    implicitWidth: 4
                    radius: 2
                    color: "#555963"
                }
                background: Item {}
            }

            ColumnLayout {
                id: pluginsCol
                width: parent.width - 8
                spacing: 10

                Text {
                    visible: settingsPanel.pluginManager.plugins.length === 0
                    text: "No plugins found in ~/.local/lib/kadrunner/plugins"
                    color: "#8b919a"
                    font.pixelSize: 13
                }

                Repeater {
                    model: settingsPanel.pluginManager.plugins
                    delegate: Rectangle {
                        id: pluginCard
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: cardInner.implicitHeight + 20
                        radius: 8
                        color: "#323438"
                        border.width: 1
                        border.color: "#40434a"

                        ColumnLayout {
                            id: cardInner
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 8

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2

                                    Text {
                                        text: modelData.name
                                        color: "#eceff4"
                                        font.pixelSize: 14
                                        font.weight: Font.Medium
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        text: modelData.description
                                        color: "#8b919a"
                                        font.pixelSize: 12
                                        wrapMode: Text.WordWrap
                                    }
                                }

                                // Enable/Disable pill
                                Rectangle {
                                    width: enLbl.implicitWidth + 18
                                    height: 28
                                    radius: 6
                                    color: modelData.enabled ? "#3b6e52" : "#44474e"
                                    border.width: 1
                                    border.color: modelData.enabled ? "#569c75" : "#565a63"

                                    Text {
                                        id: enLbl
                                        anchors.centerIn: parent
                                        text: modelData.enabled ? "Enabled" : "Disabled"
                                        color: "#ffffff"
                                        font.pixelSize: 12
                                    }

                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: settingsPanel.pluginManager.setPluginEnabled(modelData.id, !modelData.enabled)
                                    }
                                }
                            }

                            // Display mode + keyword + Configure row
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8
                                opacity: modelData.enabled ? 1.0 : 0.45

                                Repeater {
                                    model: [
                                        { id: "on_keyword", label: "On Keyword", allowed: modelData.hasView },
                                        { id: "pinned_below", label: "Pinned Below", allowed: modelData.hasView },
                                        { id: "results_only", label: "Results Only", allowed: modelData.hasResults }
                                    ]
                                    delegate: Rectangle {
                                        required property var modelData
                                        readonly property var pData: pluginCard.modelData
                                        readonly property bool selected: pData.displayMode === modelData.id
                                        visible: modelData.allowed
                                        width: dmLbl.implicitWidth + 14
                                        height: 26
                                        radius: 5
                                        color: selected ? "#4b6eaf" : (dmMouse.containsMouse ? "#3d4046" : "#292b2f")
                                        border.width: 1
                                        border.color: selected ? "#6286c9" : "#44474e"

                                        Text {
                                            id: dmLbl
                                            anchors.centerIn: parent
                                            text: modelData.label
                                            color: selected ? "#ffffff" : "#c5cad3"
                                            font.pixelSize: 11
                                        }

                                        MouseArea {
                                            id: dmMouse
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            enabled: pData.enabled
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: settingsPanel.pluginManager.setPluginDisplayMode(pData.id, modelData.id)
                                        }
                                    }
                                }

                                // Trigger keyword input
                                Rectangle {
                                    visible: modelData.hasView && modelData.displayMode === "on_keyword"
                                    width: 110
                                    height: 26
                                    radius: 5
                                    color: "#222428"
                                    border.width: 1
                                    border.color: kwInput.activeFocus ? "#6286c9" : "#44474e"

                                    TextField {
                                        id: kwInput
                                        anchors.fill: parent
                                        anchors.leftMargin: 8
                                        anchors.rightMargin: 8
                                        background: null
                                        color: "#eceff4"
                                        text: pluginCard.modelData.keyword
                                        placeholderText: "keyword"
                                        placeholderTextColor: "#6d727c"
                                        font.pixelSize: 12
                                        verticalAlignment: TextInput.AlignVCenter
                                        enabled: pluginCard.modelData.enabled
                                        onTextEdited: settingsPanel.pluginManager.setPluginKeyword(pluginCard.modelData.id, text)
                                    }
                                }

                                Item { Layout.fillWidth: true }

                                Rectangle {
                                    visible: modelData.hasConfig
                                    width: cfgBtnLbl.implicitWidth + 16
                                    height: 26
                                    radius: 5
                                    color: cfgBtnMouse.containsMouse ? "#454952" : "#292b2f"
                                    border.width: 1
                                    border.color: "#4d5159"

                                    Text {
                                        id: cfgBtnLbl
                                        anchors.centerIn: parent
                                        text: "Configure →"
                                        color: "#eceff4"
                                        font.pixelSize: 11
                                    }

                                    MouseArea {
                                        id: cfgBtnMouse
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: settingsPanel.configuringPlugin = pluginCard.modelData
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        // Plugin Config sub-view
        Flickable {
            visible: settingsPanel.configuringPlugin !== null
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentHeight: cfgLoader.item ? cfgLoader.item.implicitHeight : 0
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: ScrollBar {
                policy: parent.contentHeight > parent.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
                width: 6
                contentItem: Rectangle {
                    implicitWidth: 4
                    radius: 2
                    color: "#555963"
                }
                background: Item {}
            }

            Loader {
                id: cfgLoader
                width: parent.width - 8
                active: settingsPanel.configuringPlugin !== null
                source: settingsPanel.configuringPlugin ? settingsPanel.configuringPlugin.configQmlUrl : ""
                onLoaded: {
                    if (item && settingsPanel.configuringPlugin) {
                        item.controller = settingsPanel.configuringPlugin.controller
                    }
                }
            }
        }
    }
}
