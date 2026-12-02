import QtQuick
import QtQuick.Controls

// A question in a placement test, a lesson, a review or a quiz. Choice options take digits; text,
// number and expression answers a field. The answer goes as soon as it is given: only right or
// wrong counts (LES.7). A stepped item (CONT.27) shows the question as a whole, the parts answered
// so far with their answers and no marks, then the part to answer now.
Card {
    id: card
    property var screen: ({})
    readonly property var item: screen.item || ({})
    readonly property bool stepped: item.kind === "stepped"
    // What is answered now: the item, or a stepped item's current part.
    readonly property var asked: stepped ? (item.parts || [])[item.part] || ({}) : item
    readonly property bool placement: screen.kind === "placement-question"
    // REV.10: a review question can open its topic's lesson.
    readonly property bool review: screen.kind === "question" && (screen.task || {}).kind === "review"
    property int chosen: -1

    function answerValue() {
        if (asked.kind === "choice")
            return chosen
        return field.item ? field.item.text.trim() : ""
    }
    function ready() { return asked.kind === "choice" ? chosen >= 0 : answerValue() !== "" }
    function send(input) { study.answer(input) }
    function primary() {
        if (ready())
            send({ answer: answerValue() })
    }
    function digit(i) {
        if (asked.kind === "choice" && i < (asked.options || []).length)
            chosen = i
    }
    // PLACE.14: only the diagnostic has "I don't know" (LES.9, REV.9, QUIZ.19); PLACE.33: it can
    // be stopped. LES.9: a lesson may look back at the example; REV.10: a review may open its lesson.
    function letter(c) {
        if (c === "d" && placement)
            send({ dontKnow: true })
        else if (c === "e" && screen.canShowExample)
            send({ showExample: true })
        else if (c === "o" && review)
            send({ openLesson: true })
    }

    onScreenChanged: { chosen = -1; if (field.item) field.item.text = ""; focusField.restart() }
    onLiveChanged: focusField.restart()
    Timer { id: focusField; interval: 0; onTriggered: if (card.live && field.item) field.item.forceActiveFocus() }

    Kicker { text: card.placement ? qsTr("Question %1").arg(card.screen.number) : qsTr("Question") }
    Md { source: card.item.prompt || ""; font.pixelSize: 19 }

    // CONT.27: the parts before this one, each with the answer given; no part is marked right or
    // wrong on a question (QUIZ.20, PLACE.2, G-CONT.27), only on its feedback.
    Repeater {
        model: card.stepped ? (card.item.parts || []).slice(0, card.item.part) : []
        Column {
            required property var modelData
            width: parent.width
            spacing: 4
            Md { source: modelData.prompt || ""; font.pixelSize: 16 }
            Text {
                width: parent.width
                text: qsTr("You said: %1").arg(modelData.response || "—")
                color: theme.muted
                font.pixelSize: 15
                wrapMode: Text.Wrap
            }
        }
    }
    Kicker { visible: card.stepped; text: qsTr("Part %1").arg((card.item.part || 0) + 1) }
    Md { visible: card.stepped && source !== ""; source: card.stepped ? card.asked.prompt || "" : ""; font.pixelSize: 18 }

    Column {
        width: parent.width
        spacing: 8
        visible: card.asked.kind === "choice"
        Repeater {
            model: card.asked.kind === "choice" ? card.asked.options : []
            Choice {
                required property string modelData
                required property int index
                number: index + 1
                label: modelData
                chosen: card.chosen === index
                enabled: card.live
                onPicked: card.digit(index)
            }
        }
    }

    Loader {
        id: field
        width: parent.width
        active: card.asked.kind !== "choice"
        sourceComponent: TextField {
            objectName: "answerField"
            enabled: card.live
            placeholderText: card.asked.kind === "number"
                             ? (card.asked.unit ? qsTr("A number, in %1").arg(card.asked.unit) : qsTr("A number"))
                             : qsTr("Your answer")
            font.pixelSize: 18
            inputMethodHints: card.asked.kind === "number" ? Qt.ImhFormattedNumbersOnly : Qt.ImhNone
        }
    }

    Row {
        spacing: 8
        visible: card.live
        Button {
            text: qsTr("Answer")
            highlighted: true
            enabled: card.ready()
            focusPolicy: Qt.NoFocus
            onClicked: card.primary()
        }
        Button {
            visible: card.placement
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
            visible: card.review
            flat: true
            focusPolicy: Qt.NoFocus
            text: qsTr("Open the lesson (O)")
            onClicked: card.letter("o")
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
