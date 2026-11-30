import QtQuick
import QtQuick.Controls

// A lesson's introduction, or a knowledge point's explanation and worked example.
Card {
    id: card
    property var screen: ({})
    readonly property bool intro: screen.kind === "lesson-intro"
    readonly property var example: screen.example || null

    function primary() { if (live) study.proceed() }

    Kicker { text: card.intro ? qsTr("In this lesson") : card.screen.title || "" }
    Md { source: card.intro ? card.screen.intro || "" : card.screen.explanation || "" }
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

    Rectangle {
        width: parent.width
        visible: !!card.example
        height: worked.implicitHeight + 32
        radius: theme.radius
        color: Qt.alpha(theme.text, 0.03)
        border.color: theme.border
        Column {
            id: worked
            x: 16; y: 16
            width: parent.width - 32
            spacing: 12
            Kicker { text: qsTr("Worked example") }
            Md { source: card.example ? card.example.problem : ""; font.weight: Font.Medium }
            Repeater {
                model: card.example ? card.example.steps : []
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
            Md { source: card.example ? "**" + qsTr("Answer:") + "** " + card.example.answer : "" }
        }
    }
    Button {
        visible: card.live
        text: card.intro ? qsTr("Begin") : qsTr("Try a question")
        highlighted: true
        focusPolicy: Qt.NoFocus
        onClicked: card.primary()
    }
}
