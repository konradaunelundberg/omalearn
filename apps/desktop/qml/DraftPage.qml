import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs

// Claude drafts a course from the learner's material or goal. It is checked like any course, and
// marked as drafted by AI.
Column {
    id: page
    spacing: 16
    property var paths: []

    function primary() { if (goal.text.trim() !== "" || paths.length > 0) start() }
    function back() { window.go("courses") }
    function start() {
        drafter.start(paths, goal.text)
        window.go("courses")
    }

    Kicker { text: qsTr("Courses") }
    Text {
        text: qsTr("Draft a course with Claude")
        color: theme.text
        font.pixelSize: 30
        font.weight: Font.DemiBold
    }
    Text {
        width: parent.width
        text: qsTr("Say what you want to learn, add material (notes, PDFs, a textbook's folder), or both. Claude writes a course; OmaLearn checks it and adds it to your courses. It takes some minutes and goes on in the background. An AI draft can be wrong: it is marked as one.")
        color: theme.muted
        font.pixelSize: 16
        wrapMode: Text.Wrap
    }
    TextArea {
        id: goal
        objectName: "longAnswer"
        width: parent.width
        height: Math.max(110, implicitHeight)
        placeholderText: qsTr("What do you want to learn? (Ctrl+Enter drafts.)")
        wrapMode: TextArea.Wrap
        font.pixelSize: 16
        Component.onCompleted: forceActiveFocus()
    }
    Repeater {
        model: page.paths
        Text {
            required property string modelData
            width: page.width
            text: "•  " + decodeURIComponent(modelData.replace("file://", ""))
            color: theme.text
            font.pixelSize: 15
            elide: Text.ElideMiddle
        }
    }
    Flow {
        width: parent.width
        spacing: 8
        Button { text: qsTr("Add files…"); focusPolicy: Qt.NoFocus; onClicked: files.open() }
        Button { text: qsTr("Add a folder…"); focusPolicy: Qt.NoFocus; onClicked: folder.open() }
        Button {
            text: qsTr("Draft the course")
            highlighted: true
            enabled: goal.text.trim() !== "" || page.paths.length > 0
            focusPolicy: Qt.NoFocus
            onClicked: page.start()
        }
        Button { text: qsTr("Cancel"); flat: true; focusPolicy: Qt.NoFocus; onClicked: page.back() }
    }

    FileDialog {
        id: files
        fileMode: FileDialog.OpenFiles
        onAccepted: page.paths = page.paths.concat(selectedFiles.map(String))
    }
    FolderDialog {
        id: folder
        onAccepted: page.paths = page.paths.concat([String(selectedFolder)])
    }
}
