import QtQuick

// One option of a choice question, picked with its number key or a click.
Rectangle {
    id: row
    property int number: 1
    property string label: ""
    property bool chosen: false
    signal picked()

    width: parent ? parent.width : 0
    height: Math.max(48, option.implicitHeight + 22)
    radius: theme.radius
    color: chosen ? Qt.alpha(theme.accent, 0.16) : mouse.containsMouse && enabled ? Qt.alpha(theme.text, 0.04) : "transparent"
    border.width: chosen ? 2 : 1
    border.color: chosen ? theme.accent : theme.border

    Text {
        id: key
        anchors { left: parent.left; leftMargin: 16; verticalCenter: parent.verticalCenter }
        text: row.number
        color: row.chosen ? theme.accent : theme.muted
        font.pixelSize: 14
        font.bold: row.chosen
    }
    Md {
        id: option
        anchors { left: key.right; leftMargin: 16; right: parent.right; rightMargin: 16; verticalCenter: parent.verticalCenter }
        width: undefined
        source: row.label
        font.pixelSize: 17
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        enabled: row.enabled
        cursorShape: Qt.PointingHandCursor
        onClicked: row.picked()
    }
}
