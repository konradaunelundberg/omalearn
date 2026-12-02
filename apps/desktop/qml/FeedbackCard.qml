import QtQuick
import QtQuick.Controls

// After every lesson and review answer: right or wrong, the expected answer and the worked
// solution. A stepped question's parts are each marked here, once it has ended (CONT.27).
Card {
    id: card
    property var screen: ({})
    readonly property var item: screen.item || ({})

    function primary() { if (live) study.proceed() }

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
    Md { source: card.item.prompt || ""; color: theme.muted; font.pixelSize: 15 }
    Repeater {
        model: card.item.kind === "stepped" ? card.item.parts || [] : []
        Row {
            required property var modelData
            width: parent.width
            spacing: 10
            Rectangle {
                width: 8; height: 8; radius: 4
                y: 8
                visible: modelData.correct !== undefined
                color: modelData.correct ? theme.good : theme.bad
            }
            Column {
                width: parent.width - 18
                spacing: 2
                Md { source: modelData.prompt || ""; font.pixelSize: 15 }
                Text {
                    width: parent.width
                    visible: modelData.response !== undefined
                    text: qsTr("You said: %1").arg(modelData.response || "—")
                          + (modelData.correct === undefined ? "" : " · " + (modelData.correct ? qsTr("Right") : qsTr("Not quite")))
                    color: theme.muted
                    font.pixelSize: 14
                    wrapMode: Text.Wrap
                }
            }
        }
    }
    Grid {
        columns: 2
        columnSpacing: 16
        rowSpacing: 6
        width: parent.width
        Text { text: qsTr("You answered"); color: theme.muted; font.pixelSize: 15 }
        Text { text: card.screen.response || "—"; color: theme.text; font.pixelSize: 15; wrapMode: Text.Wrap; width: card.width - 200 }
        Text { text: qsTr("Answer"); color: theme.muted; font.pixelSize: 15 }
        Md { source: card.screen.expected || ""; font.pixelSize: 15; width: card.width - 200 }
    }

    Column {
        width: parent.width
        spacing: 8
        visible: !!card.screen.solution
        Kicker { text: qsTr("Worked solution") }
        Md { source: card.screen.solution || "" }
    }
    // CONT.41: a note on the wrong answer given, beside the solution.
    Column {
        width: parent.width
        spacing: 8
        visible: !!card.screen.misconception
        Kicker { text: qsTr("About your answer") }
        Md { objectName: "misconception"; source: card.screen.misconception || "" }
    }
    Button {
        visible: card.live
        text: qsTr("Go on")
        highlighted: true
        focusPolicy: Qt.NoFocus
        onClicked: card.primary()
    }
}
