import QtQuick
import QtQuick.Controls

// After every lesson and review answer: right or wrong, the expected answer and the worked solution.
Card {
    id: card
    property var screen: ({})
    readonly property bool selfrated: screen.selfRating !== undefined
    readonly property var names: ({ again: qsTr("Again"), hard: qsTr("Hard"), good: qsTr("Good"), easy: qsTr("Easy"),
                                    1: qsTr("Again"), 2: qsTr("Hard"), 3: qsTr("Good"), 4: qsTr("Easy") })

    function primary() { if (live) study.proceed() }
    function letter(c) { if (live && c === "k" && screen.canKeep) study.keep() }

    Row {
        spacing: 10
        Rectangle {
            width: 10; height: 10; radius: 5
            anchors.verticalCenter: parent.verticalCenter
            color: card.screen.correct ? theme.good : theme.bad
        }
        Text {
            text: card.screen.correct ? qsTr("Right") : qsTr("Not quite")
            color: card.screen.correct ? theme.good : theme.bad
            font.pixelSize: 20
            font.weight: Font.DemiBold
        }
    }
    Md { source: card.screen.item ? card.screen.item.prompt : ""; color: theme.muted; font.pixelSize: 15 }
    Grid {
        columns: 2
        columnSpacing: 16
        rowSpacing: 6
        width: parent.width
        visible: !card.selfrated
        Text { text: qsTr("You answered"); color: theme.muted; font.pixelSize: 15 }
        Text { text: card.screen.response || "—"; color: theme.text; font.pixelSize: 15; wrapMode: Text.Wrap; width: card.width - 200 }
        Text { text: qsTr("Answer"); color: theme.muted; font.pixelSize: 15 }
        Md { source: card.screen.expected || ""; font.pixelSize: 15; width: card.width - 200 }
    }
    Md {
        visible: !!card.screen.misconception
        source: card.screen.misconception || ""
        color: theme.warn
    }

    Column {
        width: parent.width
        spacing: 8
        visible: card.selfrated
        Text {
            width: parent.width
            text: qsTr("Your rating: %1").arg(card.names[card.screen.selfRating] || "")
                  + (card.screen.rating !== card.screen.selfRating ? " · " + qsTr("counts as: %1").arg(card.names[card.screen.rating] || "") : "")
            color: theme.text
            font.pixelSize: 15
            wrapMode: Text.Wrap
        }
        Text {
            width: parent.width
            visible: card.live && study.opinion === "asking" && !card.screen.secondOpinion
            text: qsTr("Claude is giving a second opinion. You can go on.")
            color: theme.muted
            font.pixelSize: 14
            font.italic: true
            wrapMode: Text.Wrap
        }
        Rectangle {
            width: parent.width
            visible: !!card.screen.secondOpinion
            height: opinionColumn.implicitHeight + 24
            radius: theme.radius
            color: Qt.alpha(theme.accent, 0.08)
            border.color: Qt.alpha(theme.accent, 0.4)
            Column {
                id: opinionColumn
                x: 12; y: 12
                width: parent.width - 24
                spacing: 8
                Text {
                    width: parent.width
                    text: card.screen.secondOpinion
                          ? qsTr("Second opinion from Claude: %1").arg(card.names[card.screen.secondOpinion.rating] || "")
                          : ""
                    color: theme.text
                    font.pixelSize: 15
                    font.weight: Font.Medium
                    wrapMode: Text.Wrap
                }
                Text {
                    width: parent.width
                    text: card.screen.secondOpinion ? card.screen.secondOpinion.reason : ""
                    color: theme.muted
                    font.pixelSize: 15
                    wrapMode: Text.Wrap
                }
                Button {
                    visible: card.live && !!card.screen.canKeep
                    text: qsTr("Keep my rating (K)")
                    focusPolicy: Qt.NoFocus
                    onClicked: card.letter("k")
                }
            }
        }
    }

    Column {
        width: parent.width
        spacing: 8
        visible: !!card.screen.solution
        Kicker { text: qsTr("Worked solution") }
        Md { source: card.screen.solution || "" }
    }
    Button {
        visible: card.live
        text: qsTr("Go on")
        highlighted: true
        focusPolicy: Qt.NoFocus
        onClicked: card.primary()
    }
}
