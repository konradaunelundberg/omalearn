import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: window
    width: 940
    height: 780
    minimumWidth: 480
    minimumHeight: 420
    visible: true
    title: "OmaLearn"
    color: theme.background

    Material.theme: theme.dark ? Material.Dark : Material.Light
    Material.accent: theme.accent
    Material.primary: theme.accent
    Material.background: theme.background
    Material.foreground: theme.text
    Material.roundedScale: Material.SmallScale

    // Where the learner is: the course's tasks, its overview, the courses, or drafting a course.
    property string page: study.courseId === "" ? "courses" : "study"
    readonly property Item current: pages.item
    // Letters and digits type while the cursor is in an answer field, so their shortcuts stand down.
    readonly property bool typing: !!activeFocusItem && activeFocusItem.cursorPosition !== undefined
    readonly property bool multiline: typing && activeFocusItem.objectName === "longAnswer"

    function go(name) {
        study.clearError()
        page = name === "study" && study.courseId === "" ? "courses" : name
    }
    // Scrolls so that `item` is in view, as far down as the page allows.
    function reveal(item) {
        if (!item)
            return
        const top = item.mapToItem(body, 0, 0).y + body.y - 24
        scrollTo.to = Math.max(0, Math.min(top, scroller.contentHeight - scroller.height))
        scrollTo.restart()
    }
    function act(name, arg) {
        if (help.visible) {
            help.visible = false
            return
        }
        if (current && current[name])
            current[name](arg)
    }

    Connections {
        target: study
        function onCourseIdChanged() { if (study.courseId !== "" && window.page === "courses") window.page = "study" }
    }

    Shortcut { sequences: ["?", "F1"]; context: Qt.ApplicationShortcut; enabled: !window.typing || sequence === "F1"; onActivated: help.visible = !help.visible }
    Shortcut { sequence: "Q"; context: Qt.ApplicationShortcut; enabled: !window.typing; onActivated: Qt.quit() }
    Shortcut { sequence: "Ctrl+Q"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }
    Shortcut { sequences: ["Return", "Enter"]; context: Qt.ApplicationShortcut; enabled: !window.multiline; onActivated: window.act("primary") }
    Shortcut { sequences: ["Ctrl+Return", "Ctrl+Enter"]; context: Qt.ApplicationShortcut; onActivated: window.act("primary") }
    Shortcut { sequence: "Space"; context: Qt.ApplicationShortcut; enabled: !window.typing; onActivated: window.act("primary") }
    Shortcut {
        sequence: "Escape"
        context: Qt.ApplicationShortcut
        onActivated: {
            if (help.visible)
                help.visible = false
            else if (window.typing)
                scroller.forceActiveFocus()
            else
                window.act("back")
        }
    }
    Shortcut { sequence: "L"; context: Qt.ApplicationShortcut; enabled: !window.typing && study.courseId !== ""; onActivated: window.go("study") }
    Shortcut { sequence: "M"; context: Qt.ApplicationShortcut; enabled: !window.typing && study.courseId !== ""; onActivated: window.go("map") }
    Shortcut { sequence: "C"; context: Qt.ApplicationShortcut; enabled: !window.typing; onActivated: window.go("courses") }
    Repeater {
        model: ["D", "E", "O", "N"]
        Item {
            required property string modelData
            Shortcut {
                sequence: modelData
                context: Qt.ApplicationShortcut
                enabled: !window.typing
                onActivated: window.act("letter", modelData.toLowerCase())
            }
        }
    }
    Repeater {
        model: 9
        Item {
            required property int index
            Shortcut {
                sequence: String(index + 1)
                context: Qt.ApplicationShortcut
                enabled: !window.typing
                onActivated: window.act("digit", index)
            }
        }
    }
    Shortcut { sequence: "Down"; context: Qt.ApplicationShortcut; enabled: !window.typing; onActivated: scroller.flick(0, -900) }
    Shortcut { sequence: "Up"; context: Qt.ApplicationShortcut; enabled: !window.typing; onActivated: scroller.flick(0, 900) }
    Shortcut { sequence: "Left"; context: Qt.ApplicationShortcut; enabled: !window.typing && window.page === "map"; onActivated: window.act("sideways", 1) }
    Shortcut { sequence: "Right"; context: Qt.ApplicationShortcut; enabled: !window.typing && window.page === "map"; onActivated: window.act("sideways", -1) }

    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        RowLayout {
            id: bar
            visible: study.courseId !== ""
            height: visible ? 52 : 0
            x: Math.max(20, (parent.width - 720) / 2)
            width: Math.min(720, parent.width - 40)
            spacing: 4

            Repeater {
                model: [
                    { page: "study", label: qsTr("Learn") },
                    { page: "map", label: qsTr("Overview") },
                    { page: "courses", label: qsTr("Courses") }
                ]
                Button {
                    required property var modelData
                    flat: true
                    focusPolicy: Qt.NoFocus
                    text: modelData.label
                    highlighted: window.page === modelData.page || (modelData.page === "courses" && window.page === "draft")
                    onClicked: window.go(modelData.page)
                }
            }
            Item { Layout.fillWidth: true }
            Text {
                text: qsTr("%1 XP").arg(study.status.xp ? study.status.xp.total : 0)
                color: theme.muted
                font.pixelSize: 14
            }
        }
        Rectangle {
            visible: bar.visible
            y: bar.height
            width: parent.width
            height: 1
            color: theme.border
        }

        Flickable {
            id: scroller
            anchors { fill: parent; topMargin: bar.height + 1 }
            contentHeight: body.height + 72
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            focus: true
            ScrollBar.vertical: ScrollBar {}
            NumberAnimation { id: scrollTo; target: scroller; property: "contentY"; duration: 240; easing.type: Easing.OutCubic }

            Column {
                id: body
                y: 32
                x: Math.max(20, (scroller.width - width) / 2)
                width: Math.min(window.page === "map" ? 1180 : 720, scroller.width - 40)
                spacing: 16

                // What went wrong is said here, in the window.
                Rectangle {
                    visible: study.error !== ""
                    width: parent.width
                    height: errorText.implicitHeight + 24
                    radius: theme.radius
                    color: Qt.alpha(theme.bad, 0.1)
                    border.color: theme.bad
                    Text {
                        id: errorText
                        x: 14
                        y: 12
                        width: parent.width - 28
                        text: study.error
                        color: theme.bad
                        font.pixelSize: 15
                        wrapMode: Text.Wrap
                    }
                }

                Loader {
                    id: pages
                    width: parent.width
                    source: {
                        switch (window.page) {
                        case "courses": return "CoursesPage.qml"
                        case "draft": return "DraftPage.qml"
                        case "map": return "MapPage.qml"
                        }
                        return study.screen.kind === "menu" ? "MenuPage.qml" : "TaskPage.qml"
                    }
                    onLoaded: scroller.contentY = 0
                }
            }
        }

        Text {
            anchors { right: parent.right; bottom: parent.bottom; margins: 12 }
            text: qsTr("? for keys")
            color: theme.muted
            opacity: 0.7
            font.pixelSize: 12
        }
    }

    Rectangle {
        id: help
        anchors.fill: parent
        visible: false
        color: Qt.alpha(theme.background, 0.92)
        MouseArea { anchors.fill: parent; onClicked: help.visible = false }

        Rectangle {
            anchors.centerIn: parent
            width: Math.min(480, parent.width - 40)
            height: keys.implicitHeight + 48
            color: theme.surface
            border.color: theme.border
            radius: theme.radius

            GridLayout {
                id: keys
                anchors { fill: parent; margins: 24 }
                columns: 2
                columnSpacing: 24
                rowSpacing: 10

                Repeater {
                    model: [
                        ["Enter", qsTr("Answer, or go on")],
                        ["Space", qsTr("Go on")],
                        ["1–9", qsTr("Pick an option or a task")],
                        ["D", qsTr("I don't know (placement test)")],
                        ["E", qsTr("Show the worked example")],
                        ["O", qsTr("Open the lesson (reviews)")],
                        ["L", qsTr("Tasks")],
                        ["M", qsTr("Overview")],
                        ["C", qsTr("Courses")],
                        ["Esc", qsTr("Leave the answer field, or go back")],
                        ["Ctrl+Enter", qsTr("Draft the course")],
                        ["↑ ↓", qsTr("Scroll")],
                        ["← →", qsTr("Scroll the topic graph sideways")],
                        ["?", qsTr("Show or hide this list")],
                        ["Q", qsTr("Quit")]
                    ]
                    delegate: RowLayout {
                        required property var modelData
                        Layout.columnSpan: 2
                        Layout.fillWidth: true
                        spacing: 24
                        Text {
                            Layout.preferredWidth: 96
                            text: modelData[0]
                            color: theme.accent
                            font.pixelSize: 15
                            font.bold: true
                        }
                        Text {
                            Layout.fillWidth: true
                            text: modelData[1]
                            color: theme.text
                            font.pixelSize: 15
                            wrapMode: Text.Wrap
                        }
                    }
                }
            }
        }
    }
}
