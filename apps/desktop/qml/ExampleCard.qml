import QtQuick
import QtQuick.Controls

// A lesson's introduction, a knowledge point's explanation and worked example, a topic in
// reference mode (LES.27, REV.10: its introduction and every point, no question), a lesson's
// look-back (LES.9: everything earlier in the attempt), or a multistep's shared context before
// its first question (CONT.44).
Card {
    id: card
    property var screen: ({})
    readonly property bool intro: screen.kind === "lesson-intro"
    readonly property bool lookBack: screen.kind === "look-back"
    readonly property bool reference: screen.kind === "reference" || lookBack
    readonly property bool context: screen.kind === "multistep-context"
    readonly property var example: screen.example || null

    function primary() { if (live) study.proceed() }

    component Worked: Rectangle {
        id: box
        property var example: null
        width: parent ? parent.width : 0
        visible: !!example
        height: visible ? worked.implicitHeight + 32 : 0
        radius: theme.radius
        color: Qt.alpha(theme.text, 0.03)
        border.color: theme.border
        Column {
            id: worked
            x: 16; y: 16
            width: parent.width - 32
            spacing: 12
            Kicker { text: qsTr("Worked example") }
            Md { source: box.example ? box.example.problem : ""; font.weight: Font.Medium }
            Repeater {
                model: box.example ? box.example.steps : []
                Column {
                    required property var modelData
                    required property int index
                    width: worked.width
                    spacing: 4
                    Text {
                        visible: !!modelData.goal
                        width: parent.width
                        text: (index + 1) + ". " + (modelData.goal || "")
                        color: theme.muted
                        font.pixelSize: 14
                        wrapMode: Text.Wrap
                    }
                    Md { source: modelData.text }
                }
            }
            Md { source: box.example ? "**" + qsTr("Answer:") + "** " + box.example.answer : "" }
        }
    }

    Kicker {
        text: card.intro ? qsTr("In this lesson") : card.context ? qsTr("The situation")
            : card.lookBack ? qsTr("Looking back") : card.screen.title || ""
    }
    Md { source: card.context ? card.screen.context || "" : card.intro || card.reference ? card.screen.intro || "" : card.screen.explanation || "" }
    Column {
        width: parent.width
        spacing: 6
        visible: card.intro
        Repeater {
            model: card.intro ? card.screen.points || [] : []
            Text {
                required property string modelData
                required property int index
                width: parent.width
                text: (index + 1) + ".  " + modelData
                color: theme.text
                font.pixelSize: 16
                wrapMode: Text.Wrap
            }
        }
    }
    Column {
        width: parent.width
        spacing: 12
        visible: card.reference
        Repeater {
            model: card.reference ? card.screen.points || [] : []
            Column {
                required property var modelData
                width: parent.width
                spacing: 8
                Text {
                    width: parent.width
                    text: modelData.title || ""
                    color: theme.text
                    font.pixelSize: 18
                    font.weight: Font.DemiBold
                    wrapMode: Text.Wrap
                }
                Md { source: modelData.explanation || "" }
                Worked { example: modelData.example || null }
            }
        }
    }

    // LES.9: the solutions of the questions answered so far in this attempt.
    Column {
        width: parent.width
        spacing: 12
        visible: card.lookBack
        Kicker { visible: (card.screen.answered || []).length > 0; text: qsTr("Your answers so far") }
        Repeater {
            model: card.lookBack ? card.screen.answered || [] : []
            Column {
                required property var modelData
                width: parent.width
                spacing: 6
                Md { source: modelData.prompt || ""; font.pixelSize: 15 }
                Text {
                    width: parent.width
                    text: qsTr("You said: %1").arg(String(modelData.response || "—"))
                          + " · " + (modelData.correct ? qsTr("Right") : qsTr("Not quite"))
                    color: modelData.correct ? theme.good : theme.bad
                    font.pixelSize: 14
                    wrapMode: Text.Wrap
                }
                Md { source: "**" + qsTr("Answer:") + "** " + (modelData.expected || ""); font.pixelSize: 15 }
                Md { visible: !!modelData.solution; source: modelData.solution || ""; font.pixelSize: 15 }
                Md { visible: !!modelData.misconception; source: modelData.misconception || ""; color: theme.muted; font.pixelSize: 15 }
            }
        }
    }

    Worked { example: card.reference ? null : card.example }
    Button {
        visible: card.live
        text: card.intro || card.context ? qsTr("Begin") : card.reference ? qsTr("Back")
            : card.screen.aside ? qsTr("Back to the question") : qsTr("Try a question")
        highlighted: true
        focusPolicy: Qt.NoFocus
        onClicked: card.primary()
    }
}
