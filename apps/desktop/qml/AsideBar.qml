import QtQuick
import QtQuick.Controls

// Under a lesson's live card: the topics it builds on, each opened in reference mode (LES.27,
// GRAPH.15), its look-back (LES.9), and a flag on what the screen shows (LES.28). The core says
// what is offered: `task.prerequisites` and `flags`.
Column {
    id: bar
    property var screen: ({})
    // Only while the lesson is open: its screens then carry `flags`, and its summary has none.
    readonly property var flags: screen.flags || []
    readonly property var prerequisites: flags.length > 0 ? (screen.task || {}).prerequisites || [] : []
    property bool flagging: false
    property bool sent: false
    spacing: 10
    visible: flags.length > 0

    onScreenChanged: {
        sent = false
        if (flags.length === 0)
            flagging = false
    }

    /** What a flag names, as the learner reads it. */
    function flagName(f, i) {
        const n = flags.slice(0, i + 1).filter(g => g.about === f.about).length
        switch (f.about) {
        case "intro": return qsTr("The introduction")
        case "example": return qsTr("Worked example: %1").arg(f.title || "")
        case "question": return qsTr("Question %1").arg(n)
        }
        return qsTr("Solution %1").arg(n)
    }

    Flow {
        width: parent.width
        spacing: 8
        visible: bar.prerequisites.length > 0
        Text {
            height: 40
            verticalAlignment: Text.AlignVCenter
            text: qsTr("Builds on:")
            color: theme.muted
            font.pixelSize: 14
        }
        Repeater {
            model: bar.prerequisites
            Button {
                required property var modelData
                objectName: "prerequisite"
                flat: true
                focusPolicy: Qt.NoFocus
                text: modelData.title
                onClicked: study.answer({ reference: modelData.topic })
            }
        }
    }
    Row {
        spacing: 8
        visible: bar.flags.length > 0
        Button {
            visible: bar.screen.kind !== "look-back"
            flat: true
            focusPolicy: Qt.NoFocus
            text: qsTr("Look back")
            onClicked: study.answer({ lookBack: true })
        }
        Button {
            flat: true
            focusPolicy: Qt.NoFocus
            text: qsTr("Flag something")
            onClicked: { bar.flagging = !bar.flagging; bar.sent = false }
        }
    }
    Column {
        width: parent.width
        spacing: 8
        visible: bar.flagging && bar.flags.length > 0
        ComboBox {
            id: what
            width: parent.width
            model: bar.flags.map((f, i) => bar.flagName(f, i))
        }
        TextArea {
            id: words
            objectName: "longAnswer" // Return writes a new line here
            width: parent.width
            wrapMode: TextEdit.Wrap
            placeholderText: qsTr("What could be explained better?")
        }
        Button {
            text: qsTr("Send")
            enabled: words.text.trim() !== ""
            focusPolicy: Qt.NoFocus
            onClicked: {
                const f = bar.flags[what.currentIndex]
                if (!f)
                    return
                study.answer({ flag: { item: f.id, text: words.text } })
                if (!study.screen.issue) {
                    words.text = ""
                    bar.flagging = false
                    bar.sent = true
                }
            }
        }
    }
    Text {
        visible: bar.sent
        width: parent.width
        text: qsTr("Thank you. The authors will read it.")
        color: theme.muted
        font.pixelSize: 14
        wrapMode: Text.Wrap
    }
}
