import QtQuick
import QtQuick.Controls

// The end of a task: a lesson's or review's result, a quiz's score, or where placement put the learner.
Card {
    id: card
    property var screen: ({})
    readonly property bool placed: screen.kind === "placed"
    readonly property bool quiz: screen.questions !== undefined

    function primary() { if (live) study.proceed() }

    Text {
        width: parent.width
        text: card.placed ? qsTr("You are placed")
              : card.quiz ? qsTr("%1 of %2 right").arg(card.screen.right).arg(card.screen.questions.length)
              : card.screen.passed ? qsTr("Well done") : qsTr("Not this time")
        color: theme.text
        font.pixelSize: 24
        font.weight: Font.DemiBold
        wrapMode: Text.Wrap
    }
    Text {
        width: parent.width
        text: card.placed
              ? qsTr("You know %1 of the %2 topics already. You can begin with these:").arg((card.screen.learned || []).length).arg((card.screen.topics || []).length)
              : (card.quiz && card.screen.timeUp ? qsTr("The time ran out.") + " " : "")
                + (!card.quiz && !card.screen.passed ? qsTr("The lesson comes back later, a little differently.") + " " : "")
                + qsTr("+%1 XP").arg(card.screen.xp || 0)
        color: theme.muted
        font.pixelSize: 16
        wrapMode: Text.Wrap
    }
    Repeater {
        model: card.placed ? card.screen.ready || [] : []
        Text {
            required property var modelData
            text: "•  " + modelData.title
            color: theme.text
            font.pixelSize: 16
        }
    }
    Repeater {
        model: card.quiz ? card.screen.questions : []
        Column {
            required property var modelData
            width: card.width - 2 * card.padding
            spacing: 4
            Md { source: (modelData.correct ? "✓ " : "✗ ") + modelData.prompt; font.pixelSize: 15 }
            Text {
                visible: !modelData.correct
                width: parent.width
                text: qsTr("You answered %1; the answer is %2.").arg(modelData.response || "—").arg(modelData.expected)
                color: theme.muted
                font.pixelSize: 14
                wrapMode: Text.Wrap
            }
            Md { visible: !modelData.correct; source: modelData.solution || ""; font.pixelSize: 14 }
        }
    }
    Button {
        visible: card.live
        text: qsTr("Go on")
        highlighted: true
        focusPolicy: Qt.NoFocus
        onClicked: card.primary()
    }
}
