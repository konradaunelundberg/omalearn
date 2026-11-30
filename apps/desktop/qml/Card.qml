import QtQuick

// A bordered panel as tall as what it holds. The live card (the one waiting for the learner) has an accent edge.
Rectangle {
    id: card
    default property alias content: column.data
    property int padding: 20
    property alias spacing: column.spacing
    property bool live: false

    width: parent ? parent.width : 0
    implicitHeight: column.implicitHeight + 2 * padding
    color: theme.surface
    border.color: live ? Qt.alpha(theme.accent, 0.6) : theme.border
    border.width: 1
    radius: theme.radius

    Column {
        id: column
        x: card.padding
        y: card.padding
        width: card.width - 2 * card.padding
        spacing: 14
    }
}
