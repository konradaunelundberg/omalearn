import QtQuick
import QtQuick.Controls

// The end of a task: a lesson's or review's result, a quiz's score, or where placement put the learner.
Card {
    id: card
    property var screen: ({})
    readonly property bool placed: screen.kind === "placed"
    readonly property bool quiz: screen.questions !== undefined
    // XP.10: the band a finished task's award came from.
    readonly property var bands: ({ bonus: qsTr("Bonus XP"), full: qsTr("Full XP"), most: qsTr("Most of the XP"),
                                    little: qsTr("A little XP"), zero: qsTr("No XP"), penalty: qsTr("XP penalty") })

    function primary() { if (live) study.proceed() }

    Text {
        width: parent.width
        text: card.placed ? (card.screen.refresher ? qsTr("Your place is up to date") : qsTr("You are placed"))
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
              ? qsTr("You know %1 of the %2 topics already: %3% of the course. You can begin with these:").arg(card.screen.learned || 0).arg(card.screen.topics || 0).arg(Math.round((card.screen.progress || 0) * 100))
              // QUIZ.50: a practice test's estimated score.
              : (card.screen.practice && typeof card.screen.estimate === "number" ? qsTr("Estimated score %1").arg(card.screen.estimate) + " · " : "")
                + (card.quiz && typeof card.screen.score === "number" ? qsTr("Score %1%").arg(Math.round(card.screen.score * 100)) + " · " : "")
                + ((card.screen.xp || 0) > 0 ? "+" : "") + qsTr("%1 XP").arg(card.screen.xp || 0)
                + (card.screen.band ? " · " + (card.bands[card.screen.band] || card.screen.band) : "")
        color: theme.muted
        font.pixelSize: 16
        wrapMode: Text.Wrap
    }
    Text {
        width: parent.width
        visible: !card.placed && text !== ""
        // XP.14, XP.17: rushed answers cost XP, and the learner is told; QUIZ.23: the time ran out.
        text: (card.screen.blownOff ? qsTr("Too many answers were rushed, so this task costs XP. Take your time.") + " " : "")
              + (card.quiz && card.screen.timeUp ? qsTr("The time ran out. The questions not answered count as wrong.") + " " : "")
              + (!card.quiz && !card.screen.passed ? qsTr("This one comes back soon, with more help.") : "")
              // CONT.52: a required multistep not passed comes back later, from its first question.
              + (card.screen.required && !card.screen.passed ? qsTr("You can take it again later, from the start.") : "")
        color: card.screen.blownOff ? theme.warn : theme.muted
        font.pixelSize: 16
        wrapMode: Text.Wrap
    }
    Text {
        // GRAPH.37: the task finished the course, and the learner is in the next one.
        objectName: "promoted"
        width: parent.width
        visible: !!card.screen.promoted
        text: card.screen.promoted ? qsTr("Course finished. You are now in %1.").arg(card.screen.promoted.title) : ""
        color: theme.accent
        font.pixelSize: 16
        font.weight: Font.Medium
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
            Md { visible: !!modelData.misconception; source: modelData.misconception || ""; font.pixelSize: 14; color: theme.muted } // CONT.41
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
