import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: cfgRoot

    property var controller: null

    readonly property var currentLocs: controller ? controller.locations : []
    readonly property var searchHits: controller ? controller.searchLocations(citySearch.text) : []

    implicitHeight: mainCol.implicitHeight + 16

    ColumnLayout {
        id: mainCol
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 8
        spacing: 12

        // Display toggles row
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Repeater {
                model: [
                    { key: "showMoon", label: "Show Moon" },
                    { key: "showPins", label: "Show Map Pins" },
                    { key: "use24Hour", label: "24-Hour Clock" }
                ]
                delegate: Rectangle {
                    required property var modelData
                    readonly property bool active: cfgRoot.controller ? Boolean(cfgRoot.controller[modelData.key]) : true

                    width: toggleLbl.implicitWidth + 20
                    height: 28
                    radius: 6
                    color: active ? "#4b6eaf" : (tMouse.containsMouse ? "#3a3d42" : "#323438")
                    border.width: 1
                    border.color: active ? "#6286c9" : "#44474e"

                    Text {
                        id: toggleLbl
                        anchors.centerIn: parent
                        text: modelData.label
                        color: active ? "#ffffff" : "#c5cad3"
                        font.pixelSize: 12
                    }

                    MouseArea {
                        id: tMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (cfgRoot.controller) {
                                cfgRoot.controller[modelData.key] = !active
                            }
                        }
                    }
                }
            }

            Item { Layout.fillWidth: true }

            Text {
                text: "Map height"
                color: "#cfd4dc"
                font.pixelSize: 12
            }

            Rectangle {
                width: 26; height: 26; radius: 5
                color: hmMouse.containsMouse ? "#3a3d42" : "#323438"
                border.width: 1; border.color: "#44474e"
                Text { anchors.centerIn: parent; text: "−"; color: "#eceff4"; font.pixelSize: 14 }
                MouseArea {
                    id: hmMouse; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                    onClicked: if (cfgRoot.controller) cfgRoot.controller.mapHeight -= 20
                }
            }

            Text {
                width: 44
                text: (cfgRoot.controller ? cfgRoot.controller.mapHeight : 250) + "px"
                color: "#eceff4"; font.pixelSize: 12
                horizontalAlignment: Text.AlignHCenter
            }

            Rectangle {
                width: 26; height: 26; radius: 5
                color: hpMouse.containsMouse ? "#3a3d42" : "#323438"
                border.width: 1; border.color: "#44474e"
                Text { anchors.centerIn: parent; text: "+"; color: "#eceff4"; font.pixelSize: 14 }
                MouseArea {
                    id: hpMouse; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                    onClicked: if (cfgRoot.controller) cfgRoot.controller.mapHeight += 20
                }
            }
        }

        // Configured locations list
        Text {
            text: "Configured Locations (" + cfgRoot.currentLocs.length + ")"
            color: "#cfd4dc"
            font.pixelSize: 13
            font.weight: Font.Medium
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4

            Repeater {
                model: cfgRoot.currentLocs
                delegate: Rectangle {
                    required property int index
                    required property var modelData
                    Layout.fillWidth: true
                    height: 32
                    radius: 6
                    color: "#323438"
                    border.width: 1
                    border.color: "#40434a"

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 6
                        spacing: 6

                        Text {
                            text: modelData.name
                            color: "#eceff4"
                            font.pixelSize: 13
                        }

                        Text {
                            text: modelData.tz + " · " + modelData.timeStr
                            color: "#8b919a"
                            font.pixelSize: 12
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                        }

                        Rectangle {
                            width: 24; height: 22; radius: 4
                            visible: index > 0
                            color: upMouse.containsMouse ? "#454952" : "#2b2d31"
                            Text { anchors.centerIn: parent; text: "↑"; color: "#cfd4dc"; font.pixelSize: 12 }
                            MouseArea {
                                id: upMouse; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                                onClicked: if (cfgRoot.controller) cfgRoot.controller.moveLocation(index, index - 1)
                            }
                        }

                        Rectangle {
                            width: 24; height: 22; radius: 4
                            visible: index < cfgRoot.currentLocs.length - 1
                            color: downMouse.containsMouse ? "#454952" : "#2b2d31"
                            Text { anchors.centerIn: parent; text: "↓"; color: "#cfd4dc"; font.pixelSize: 12 }
                            MouseArea {
                                id: downMouse; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                                onClicked: if (cfgRoot.controller) cfgRoot.controller.moveLocation(index, index + 1)
                            }
                        }

                        Rectangle {
                            width: 24; height: 22; radius: 4
                            color: rmMouse.containsMouse ? "#7f333a" : "#2b2d31"
                            Text { anchors.centerIn: parent; text: "✕"; color: "#f2b8b5"; font.pixelSize: 11 }
                            MouseArea {
                                id: rmMouse; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                                onClicked: if (cfgRoot.controller) cfgRoot.controller.removeLocation(index)
                            }
                        }
                    }
                }
            }
        }

        // Add Location search
        Text {
            text: "Add Location"
            color: "#cfd4dc"
            font.pixelSize: 13
            font.weight: Font.Medium
        }

        Rectangle {
            Layout.fillWidth: true
            height: 34
            radius: 6
            color: "#222428"
            border.width: 1
            border.color: citySearch.activeFocus ? "#6286c9" : "#44474e"

            TextField {
                id: citySearch
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                background: null
                color: "#eceff4"
                placeholderText: "Search city, timezone, or country code (e.g. Tokyo, Berlin, US)..."
                placeholderTextColor: "#787e88"
                font.pixelSize: 13
                verticalAlignment: TextInput.AlignVCenter
                selectByMouse: true
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4

            Repeater {
                model: cfgRoot.searchHits
                delegate: Rectangle {
                    required property var modelData
                    Layout.fillWidth: true
                    height: 30
                    radius: 5
                    color: hitMouse.containsMouse ? "#353840" : "#2a2c30"
                    border.width: 1
                    border.color: "#383b42"

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 6
                        spacing: 8

                        Text {
                            text: modelData.name
                            color: "#eceff4"
                            font.pixelSize: 12
                            font.weight: Font.Medium
                        }

                        Text {
                            text: modelData.tz + " (" + modelData.countryCodes + ")"
                            color: "#8b919a"
                            font.pixelSize: 11
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                        }

                        Rectangle {
                            width: addLbl.implicitWidth + 14
                            height: 22
                            radius: 4
                            color: hitMouse.containsMouse ? "#4b6eaf" : "#3a4966"
                            Text {
                                id: addLbl
                                anchors.centerIn: parent
                                text: "+ Add"
                                color: "#ffffff"
                                font.pixelSize: 11
                            }
                        }
                    }

                    MouseArea {
                        id: hitMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (cfgRoot.controller) {
                                cfgRoot.controller.addLocation(modelData.name, modelData.tz, modelData.lat, modelData.lon)
                            }
                        }
                    }
                }
            }
        }
    }
}
