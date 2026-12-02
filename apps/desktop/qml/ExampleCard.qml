import QtQuick
import QtQuick.Controls

// A lesson's introduction, a knowledge point's explanation and worked example, or a review's look
// at its topic's lesson (`reference`, REV.10: every point, then back to the question), or a
// multistep's shared context before its first question (CONT.44).
Card {
    id: card
    property var screen: ({})
    readonly property bool intro: screen.kind === "lesson-intro"
    readonly property bool reference: screen.kind === "reference"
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

    Kicker { text: card.intro ? qsTr("In this lesson") : card.context ? qsTr("The situation") : card.screen.title || "" }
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

    Worked { example: card.reference ? null : card.example }
    Button {
        visible: card.live
        text: card.intro || card.context ? qsTr("Begin") : card.reference ? qsTr("Back to the question") : qsTr("Try a question")
        highlighted: true
        focusPolicy: Qt.NoFocus
        onClicked: card.primary()
    }
}
