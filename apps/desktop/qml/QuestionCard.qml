import QtQuick
import QtQuick.Controls

// A question in a placement test, a lesson, a review or a quiz. Choice options take digits; text,
// number and expression answers a field. The answer goes as soon as it is given: only right or
// wrong counts (LES.7). A stepped item (CONT.27) shows the question as a whole, the parts answered
// so far with their answers and no marks, then the part to answer now. A select question (CONT.42)
// has a drop-down where each `[[n]]` stands in its text; digits fill the blanks in turn.
Card {
    id: card
    property var screen: ({})
    readonly property var item: screen.item || ({})
    readonly property bool stepped: item.kind === "stepped"
    // What is answered now: the item, or a stepped item's current part.
    readonly property var asked: stepped ? (item.parts || [])[item.part] || ({}) : item
    readonly property bool select: asked.kind === "select"
    readonly property bool typed: asked.kind !== "choice" && !select
    readonly property bool placement: screen.kind === "placement-question"
    // REV.10: a review question can open its topic's lesson; CONT.44: so can a multistep question.
    readonly property bool review: screen.kind === "question" && ["review", "multistep"].includes((screen.task || {}).kind)
    property int chosen: -1
    // A select question's option picked in each blank (-1 for none yet), and the blank digits fill next.
    property var picks: []
    property int blank: 0

    function answerValue() {
        if (asked.kind === "choice")
            return chosen
        if (select)
            return picked()
        return field.item ? field.item.text.trim() : ""
    }
    function ready() {
        if (asked.kind === "choice")
            return chosen >= 0
        if (select)
            return picked().length > 0 && picked().every(p => p >= 0)
        return answerValue() !== ""
    }
    // The picks for the blanks on screen (a new question starts with none).
    function picked() {
        const n = (asked.blanks || []).length
        return picks.length === n ? picks : new Array(n).fill(-1)
    }
    function pick(b, i) {
        const p = picked().slice()
        p[b] = i
        picks = p
        blank = (b + 1) % Math.max(1, p.length)
    }
    // The prompt cut at its blanks: text pieces and the blanks between them, in order.
    function pieces(prompt) {
        const out = []
        const marker = /\[\[(\d+)\]\]/g
        let last = 0, m
        while ((m = marker.exec(prompt)) !== null) {
            out.push({ text: prompt.slice(last, m.index), blank: -1 })
            out.push({ text: "", blank: parseInt(m[1]) - 1 })
            last = marker.lastIndex
        }
        out.push({ text: prompt.slice(last), blank: -1 })
        return out.filter(p => p.blank >= 0 || p.text.trim() !== "")
    }
    function send(input) { study.answer(input) }
    function primary() {
        if (ready())
            send({ answer: answerValue() })
    }
    function digit(i) {
        if (asked.kind === "choice" && i < (asked.options || []).length)
            chosen = i
        if (select && blank < picked().length && i < ((asked.blanks || [])[blank] || {}).options.length)
            pick(blank, i)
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

    onScreenChanged: {
        chosen = -1
        picks = []
        blank = 0
        if (field.item)
            field.item.text = ""
        focusField.restart()
    }
    onLiveChanged: focusField.restart()
    Timer { id: focusField; interval: 0; onTriggered: if (card.live && field.item) field.item.forceActiveFocus() }

    // CONT.44: a multistep's shared context stays beside each of its questions.
    Md { visible: !!card.screen.context; source: card.screen.context || ""; color: theme.muted }
    Kicker { text: card.placement ? qsTr("Question %1").arg(card.screen.number) : qsTr("Question") }
    Md { visible: !(card.select && !card.stepped) && source !== ""; source: card.item.prompt || ""; font.pixelSize: 19 }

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
    Md { visible: card.stepped && !card.select && source !== ""; source: card.stepped ? card.asked.prompt || "" : ""; font.pixelSize: 18 }

    // CONT.42: the text with a drop-down at each blank, every blank answered at once.
    Flow {
        id: blanks
        width: parent.width
        spacing: 6
        visible: card.select
        Repeater {
            model: card.select ? card.pieces(card.asked.prompt || "") : []
            Item {
                id: piece
                required property var modelData
                readonly property bool isBlank: modelData.blank >= 0
                width: isBlank ? box.width : words.width
                height: isBlank ? box.height : words.height
                Md {
                    id: words
                    visible: !piece.isBlank
                    source: piece.isBlank ? " " : piece.modelData.text
                    width: Math.min(implicitWidth, blanks.width)
                    font.pixelSize: card.stepped ? 18 : 19
                    anchors.verticalCenter: parent.verticalCenter
                }
                ComboBox {
                    id: box
                    objectName: "blank" + piece.modelData.blank
                    visible: piece.isBlank
                    enabled: card.live
                    focusPolicy: Qt.NoFocus
                    model: piece.isBlank ? (((card.asked.blanks || [])[piece.modelData.blank] || {}).options || []).map(o => study.markdown(o)) : []
                    currentIndex: piece.isBlank ? (card.picked()[piece.modelData.blank] ?? -1) : -1
                    displayText: currentIndex < 0 ? "(" + (piece.modelData.blank + 1) + ")" : currentText
                    implicitContentWidthPolicy: ComboBox.WidestText
                    onActivated: index => card.pick(piece.modelData.blank, index)
                }
            }
        }
    }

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
        active: card.typed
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
