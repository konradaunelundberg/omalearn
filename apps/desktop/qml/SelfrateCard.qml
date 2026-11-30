import QtQuick

// The learner compares their own answer with the model answer and rates it.
Card {
    id: card
    property var screen: ({})

    function primary() {}
    function digit(i) { if (live && i < 4) study.answer({ rating: ["again", "hard", "good", "easy"][i] }) }

    Kicker { text: qsTr("Rate your answer") }
    Md { source: card.screen.item ? card.screen.item.prompt : ""; color: theme.muted }
    Kicker { text: qsTr("Your answer") }
    Text {
        width: parent.width
        text: card.screen.response || "—"
        color: theme.text
        font.pixelSize: 16
        wrapMode: Text.Wrap
    }
    Kicker { text: qsTr("Model answer") }
    Md { source: card.screen.answer || "" }
    Column {
        width: parent.width
        spacing: 6
        visible: (card.screen.rubric || []).length > 0
        Kicker { text: qsTr("A good answer") }
        Repeater {
            model: card.screen.rubric || []
            Md { required property string modelData; source: "• " + modelData; font.pixelSize: 15 }
        }
    }
    Column {
        width: parent.width
        spacing: 8
        visible: card.live
        Repeater {
            model: [qsTr("Again: I could not answer it"), qsTr("Hard: right, with real effort"), qsTr("Good: right"), qsTr("Easy: right, without effort")]
            Choice {
                required property string modelData
                required property int index
                number: index + 1
                label: modelData
                onPicked: card.digit(index)
            }
        }
    }
}
