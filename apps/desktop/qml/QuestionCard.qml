import QtQuick
import QtQuick.Controls

// A question in a placement test, a lesson, a review or a quiz. Choice options take digits; text
// and number answers a field. Lessons and reviews then ask how sure the learner is.
Card {
    id: card
    property var screen: ({})
    readonly property var item: screen.item || ({})
    readonly property bool placement: screen.kind === "placement-question"
    readonly property bool quiz: screen.kind === "quiz-question"
    readonly property bool selfrated: item.kind === "selfrated"
    // "answer", then "confidence" (lessons, reviews and quizzes) or "rate" (a self-rated placement question).
    property string stage: "answer"
    property var chosen: []

    function answerValue() {
        if (item.kind === "choice")
            return item.multiple ? chosen.slice().sort() : chosen[0]
        return field.item ? field.item.text.trim() : ""
    }
    function ready() { return item.kind === "choice" ? chosen.length > 0 : answerValue() !== "" }
    function send(input) {
        stage = "answer"
        study.answer(input)
    }
    function primary() {
        if (stage !== "answer" || !ready())
            return
        if (placement && !selfrated) {
            send({ answer: answerValue() })
            return
        }
        stage = placement ? "rate" : "confidence"
        card.forceActiveFocus()
    }
    function digit(i) {
        if (stage === "confidence") {
            if (i < 3)
                send({ answer: answerValue(), confidence: ["sure", "unsure", "guessing"][i] })
        } else if (stage === "rate") {
            if (i < 4)
                send({ rating: i + 1 })
        } else if (item.kind === "choice" && i < (item.options || []).length) {
            if (!item.multiple)
                chosen = [i]
            else
                chosen = chosen.indexOf(i) < 0 ? chosen.concat([i]) : chosen.filter(c => c !== i)
        }
    }
    function letter(c) {
        if (c === "d" && !quiz)
            send({ dontKnow: true })
        else if (c === "e" && screen.canShowExample)
            send({ showExample: true })
    }
    function back() {
        if (stage !== "answer")
            stage = "answer"
    }

    onScreenChanged: { chosen = []; stage = "answer"; focusField.restart() }
    onLiveChanged: focusField.restart()
    Timer { id: focusField; interval: 0; onTriggered: if (card.live && field.item) field.item.forceActiveFocus() }

    Kicker { text: card.placement ? qsTr("Question %1").arg(card.screen.number) : qsTr("Question") }
    Md { source: card.item.prompt || ""; font.pixelSize: 19 }

    Column {
        width: parent.width
        spacing: 8
        visible: card.item.kind === "choice"
        Text {
            visible: !!card.item.multiple
            text: qsTr("Pick every right option.")
            color: theme.muted
            font.pixelSize: 14
        }
        Repeater {
            model: card.item.kind === "choice" ? card.item.options : []
            Choice {
                required property string modelData
                required property int index
                number: index + 1
                label: modelData
                chosen: card.chosen.indexOf(index) >= 0
                enabled: card.stage === "answer"
                onPicked: card.digit(index)
            }
        }
    }

    Loader {
        id: field
        width: parent.width
        active: card.item.kind !== "choice"
        sourceComponent: card.selfrated ? longField : shortField
    }
    Component {
        id: shortField
        TextField {
            objectName: "answerField"
            enabled: card.stage === "answer"
            placeholderText: card.item.kind === "number"
                             ? (card.item.unit ? qsTr("A number, in %1").arg(card.item.unit) : qsTr("A number"))
                             : qsTr("Your answer")
            font.pixelSize: 18
            inputMethodHints: card.item.kind === "number" ? Qt.ImhFormattedNumbersOnly : Qt.ImhNone
        }
    }
    Component {
        id: longField
        TextArea {
            objectName: "longAnswer"
            enabled: card.stage === "answer"
            placeholderText: qsTr("Write your answer. Ctrl+Enter sends it.")
            wrapMode: TextArea.Wrap
            font.pixelSize: 17
            height: Math.max(120, implicitHeight)
        }
    }

    Column {
        width: parent.width
        spacing: 8
        visible: card.stage === "confidence"
        Text { text: qsTr("How sure are you?"); color: theme.text; font.pixelSize: 16; font.weight: Font.Medium }
        Repeater {
            model: [qsTr("Sure"), qsTr("Unsure"), qsTr("Guessing")]
            Choice {
                required property string modelData
                required property int index
                number: index + 1
                label: modelData
                onPicked: card.digit(index)
            }
        }
    }
    Column {
        width: parent.width
        spacing: 8
        visible: card.stage === "rate"
        Kicker { text: qsTr("Model answer") }
        Md { objectName: "placementAnswer"; source: card.screen.answer || "" }
        Kicker { visible: (card.screen.rubric || []).length > 0; text: qsTr("A good answer") }
        Repeater {
            model: card.screen.rubric || []
            Md { required property string modelData; source: "• " + modelData; font.pixelSize: 15 }
        }
        Text { text: qsTr("How well did you answer?"); color: theme.text; font.pixelSize: 16; font.weight: Font.Medium }
        Repeater {
            model: [qsTr("Again: I could not"), qsTr("Hard: with real effort"), qsTr("Good"), qsTr("Easy")]
            Choice {
                required property string modelData
                required property int index
                number: index + 1
                label: modelData
                onPicked: card.digit(index)
            }
        }
    }

    Row {
        spacing: 8
        visible: card.stage === "answer"
        Button {
            text: card.item.kind === "choice" || card.placement ? qsTr("Answer") : qsTr("Answer…")
            highlighted: true
            enabled: card.ready()
            focusPolicy: Qt.NoFocus
            onClicked: card.primary()
        }
        Button {
            visible: !card.quiz
            flat: true
            focusPolicy: Qt.NoFocus
            text: qsTr("I don't know (D)")
            onClicked: card.letter("d")
        }
        Button {
            visible: !!card.screen.canShowExample
            flat: true
            focusPolicy: Qt.NoFocus
            text: qsTr("Example (E)")
            onClicked: card.letter("e")
        }
        Button {
            visible: card.placement
            flat: true
            focusPolicy: Qt.NoFocus
            text: qsTr("Stop the test")
            onClicked: card.send({ stop: true })
        }
    }
}
