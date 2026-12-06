import QtQuick
import QtQuick.Layouts
import KadRunner.SunMap 1.0

Item {
    id: root

    property var controller: null

    readonly property int mapH: controller ? controller.mapHeight : 250
    readonly property var locs: controller ? controller.locations : []
    readonly property bool hasClocks: locs && locs.length > 0

    implicitHeight: mapH + (hasClocks ? clockStrip.height : 0)

    Rectangle {
        id: mapContainer
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: root.mapH
        color: "#1e293b"
        clip: true

        SunMapItem {
            id: sunMap
            anchors.fill: parent
            locations: root.locs
            showMoon: root.controller ? root.controller.showMoon : true
            showPins: root.controller ? root.controller.showPins : true
            timestampSecs: root.controller ? root.controller.timestampSecs : 0
        }

        // Top overlay header bar (matching timeanddate style)
        Rectangle {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            height: 24
            color: Qt.rgba(0.08, 0.11, 0.17, 0.72)

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10

                Text {
                    text: "☀ Sun Map"
                    color: "#e2e8f0"
                    font.pixelSize: 11
                    font.weight: Font.DemiBold
                }

                Item { Layout.fillWidth: true }

                Text {
                    text: root.controller ? root.controller.utcTimeText : ""
                    color: "#f8fafc"
                    font.pixelSize: 11
                    font.weight: Font.Medium
                }
            }
        }
    }

    Rectangle {
        id: clockStrip
        visible: root.hasClocks
        anchors.top: mapContainer.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        height: clockFlow.implicitHeight + 16
        color: "#252629"

        Rectangle {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            height: 1
            color: "#3a3c40"
        }

        Flow {
            id: clockFlow
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 8
            spacing: 8

            Repeater {
                model: root.locs
                delegate: Rectangle {
                    id: card
                    required property int index
                    required property var modelData

                    property bool copiedFlash: false

                    width: Math.max(150, cardCol.implicitWidth + 20)
                    height: 52
                    radius: 6
                    color: copiedFlash ? "#35533e" : (cardMouse.containsMouse ? "#36383e" : "#2e3035")
                    border.width: 1
                    border.color: copiedFlash ? "#528c64" : "#3f4249"

                    Timer {
                        id: flashTimer
                        interval: 900
                        onTriggered: card.copiedFlash = false
                    }

                    ColumnLayout {
                        id: cardCol
                        anchors.centerIn: parent
                        spacing: 2

                        RowLayout {
                            spacing: 6

                            Text {
                                text: card.modelData.isDay ? "☀" : "☾"
                                color: card.modelData.isDay ? "#fbbf24" : "#93c5fd"
                                font.pixelSize: 12
                            }

                            Text {
                                text: card.modelData.name
                                color: "#eceff4"
                                font.pixelSize: 13
                                font.weight: Font.Medium
                            }

                            Rectangle {
                                visible: (card.modelData.dayDelta || "").length > 0
                                radius: 3
                                color: "#3d4659"
                                implicitWidth: deltaTxt.implicitWidth + 8
                                implicitHeight: 15
                                Text {
                                    id: deltaTxt
                                    anchors.centerIn: parent
                                    text: card.modelData.dayDelta || ""
                                    color: "#cbd5e1"
                                    font.pixelSize: 10
                                }
                            }
                        }

                        RowLayout {
                            spacing: 6

                            Text {
                                text: card.copiedFlash ? "Copied!" : card.modelData.timeStr
                                color: card.copiedFlash ? "#86efac" : "#ffffff"
                                font.pixelSize: 14
                                font.weight: Font.Bold
                            }

                            Text {
                                text: card.modelData.tzAbbr + " (" + card.modelData.utcOffset + ")"
                                color: "#9aa0a6"
                                font.pixelSize: 11
                            }
                        }
                    }

                    MouseArea {
                        id: cardMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (root.controller && root.controller.copyLocationTime(card.index)) {
                                card.copiedFlash = true
                                flashTimer.restart()
                            }
                        }
                    }
                }
            }
        }
    }
}
