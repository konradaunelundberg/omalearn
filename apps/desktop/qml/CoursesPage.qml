import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs

// The courses on this computer, adding one from a package folder or a pack, and drafting one with Claude.
Column {
    id: page
    spacing: 16
    readonly property var courses: study.courses

    function open(i) {
        if (i < courses.length && study.openCourse(courses[i].id))
            window.go("study")
    }
    function primary() { if (courses.length > 0) open(0) }
    function digit(i) { open(i) }
    function letter(c) {}
    function back() { if (study.courseId !== "") window.go("study") }

    Kicker { text: "OmaLearn" }
    Text {
        text: qsTr("Courses")
        color: theme.text
        font.pixelSize: 30
        font.weight: Font.DemiBold
    }
    Text {
        width: parent.width
        visible: page.courses.length === 0
        text: qsTr("No course yet. Add a course package or pack, or draft one with Claude.")
        color: theme.muted
        font.pixelSize: 16
        wrapMode: Text.Wrap
    }

    Repeater {
        model: page.courses
        Rectangle {
            id: row
            required property var modelData
            required property int index
            readonly property bool current: modelData.id === study.courseId
            width: page.width
            height: 64
            radius: theme.radius
            color: current ? Qt.alpha(theme.accent, 0.12) : mouse.containsMouse ? Qt.alpha(theme.text, 0.04) : theme.surface
            border.color: current ? theme.accent : theme.border
            Text {
                id: key
                x: 18
                anchors.verticalCenter: parent.verticalCenter
                text: row.index < 9 ? row.index + 1 : ""
                color: row.current ? theme.accent : theme.muted
                font.pixelSize: 15
                font.bold: true
            }
            Column {
                anchors { left: key.right; leftMargin: 18; right: parent.right; rightMargin: 18; verticalCenter: parent.verticalCenter }
                spacing: 2
                Text { width: parent.width; text: row.modelData.title; color: theme.text; font.pixelSize: 18; elide: Text.ElideRight }
                Text { text: qsTr("%n topic(s)", "", row.modelData.topics); color: theme.muted; font.pixelSize: 14 }
            }
            MouseArea { id: mouse; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: page.open(row.index) }
        }
    }

    Card {
        visible: drafter.busy || drafter.problem !== ""
        Kicker { text: qsTr("Drafting with Claude") }
        Text {
            width: parent.width
            text: drafter.busy ? drafter.status : drafter.problem
            color: drafter.busy ? theme.text : theme.bad
            font.pixelSize: 16
            wrapMode: Text.Wrap
        }
        BusyIndicator { visible: drafter.busy; running: visible; width: 32; height: 32 }
        Button { visible: drafter.busy; flat: true; text: qsTr("Stop drafting"); focusPolicy: Qt.NoFocus; onClicked: drafter.cancel() }
    }

    Flow {
        width: parent.width
        spacing: 8
        Button { text: qsTr("Add a course folder…"); focusPolicy: Qt.NoFocus; onClicked: folderDialog.open() }
        Button { text: qsTr("Add a course pack…"); focusPolicy: Qt.NoFocus; onClicked: fileDialog.open() }
        Button {
            visible: drafter.available
            enabled: !drafter.busy
            highlighted: true
            text: qsTr("Draft a course with Claude…")
            focusPolicy: Qt.NoFocus
            onClicked: window.go("draft")
        }
    }

    FolderDialog {
        id: folderDialog
        title: qsTr("A course package: the folder with course.yaml")
        onAccepted: if (study.importCourse(selectedFolder)) window.go("study")
    }
    FileDialog {
        id: fileDialog
        title: qsTr("A course pack")
        nameFilters: [qsTr("Course packs (*.json)")]
        onAccepted: if (study.importCourse(selectedFile)) window.go("study")
    }
}
