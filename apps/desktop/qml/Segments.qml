import QtQuick

// Progress through a task: one segment per step, the current one half lit.
Row {
    id: bar
    property int count: 1
    property int done: 0
    property bool finished: false
    spacing: 4
    width: parent ? parent.width : 0

    Repeater {
        model: Math.max(1, bar.count)
        Rectangle {
            width: (bar.width - bar.spacing * (Math.max(1, bar.count) - 1)) / Math.max(1, bar.count)
            height: 6
            radius: 3
            color: bar.finished || index < bar.done ? theme.accent : index === bar.done ? Qt.alpha(theme.accent, 0.45) : theme.border
            Behavior on color { ColorAnimation { duration: 200 } }
        }
    }
}
