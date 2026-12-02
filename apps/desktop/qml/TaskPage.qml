import QtQuick

// An open task: its screens stacked as cards under a segmented progress bar. The last card is live.
Column {
    id: page
    spacing: 16
    readonly property var screen: study.screen
    readonly property var task: screen.task || ({})
    readonly property Item live: cards.count > 0 ? cards.itemAt(cards.count - 1).item : null
    property real secondsLeft: 0

    function primary() { if (live && live.primary) live.primary() }
    function digit(i) { if (live && live.digit) live.digit(i) }
    function letter(c) { if (live && live.letter) live.letter(c) }
    function back() { if (live && live.back) live.back() }

    function kicker() {
        switch (task.kind) {
        case "lesson": return qsTr("Lesson")
        case "review": return qsTr("Review")
        case "quiz": return task.exam === "final" ? qsTr("Final exam") : task.exam === "midterm" ? qsTr("Midterm exam")
                          : task.practice ? qsTr("Practice test") : qsTr("Quiz")
        case "multistep": return qsTr("Multistep task")
        }
        // LES.27: a learned topic read from the menu, outside any task.
        return screen.kind === "reference" ? qsTr("Reference") : screen.refresher ? qsTr("Refresher test") : qsTr("Placement test")
    }

    Kicker {
        text: page.kicker() + (page.task.kind === "quiz" && page.screen.kind !== "summary"
                               ? " · " + qsTr("question %1 of %2").arg(page.task.question).arg(page.task.questions)
                                 + " · " + qsTr("%1 min left").arg(Math.max(0, Math.ceil(page.secondsLeft / 60)))
                               : page.task.kind === "multistep" && page.screen.kind !== "summary"
                               ? " · " + qsTr("question %1 of %2").arg(page.task.question).arg(page.task.questions)
                               // REP.7: a review of another course names it.
                               : page.task.courseTitle ? " · " + qsTr("from %1").arg(page.task.courseTitle)
                               : "")
    }
    Text {
        width: parent.width
        text: page.task.title || (page.task.kind === "quiz" ? page.kicker() : !page.task.kind && page.screen.kind === "reference" ? page.screen.title || "" : qsTr("Where should you start?"))
        color: theme.text
        font.pixelSize: 28
        font.weight: Font.DemiBold
        wrapMode: Text.Wrap
    }
    Segments {
        visible: !!page.task.kind || page.screen.kind !== "reference"
        readonly property bool counted: page.task.kind === "quiz" || page.task.kind === "multistep"
        count: page.task.kind === "lesson" ? page.task.points : counted ? page.task.questions : 1
        done: page.task.kind === "lesson" ? page.task.point : counted ? page.task.question - 1 : 0
        finished: page.screen.kind === "summary" || page.screen.kind === "placed"
    }
    Item { width: 1; height: 4 }

    Repeater {
        id: cards
        model: study.cards
        Loader {
            required property var modelData
            required property int index
            width: page.width
            readonly property bool isLive: index === cards.count - 1
            source: {
                switch (modelData.kind) {
                case "feedback": return "FeedbackCard.qml"
                case "lesson-intro":
                case "multistep-context":
                case "example":
                case "reference":
                case "look-back": return "ExampleCard.qml"
                case "summary":
                case "placed": return "SummaryCard.qml"
                }
                return "QuestionCard.qml"
            }
            onLoaded: {
                item.screen = Qt.binding(() => modelData)
                item.live = Qt.binding(() => isLive)
            }
        }
        onItemAdded: (i, item) => reveal.restart()
    }
    AsideBar { width: page.width; screen: page.screen }
    // After the cards change, the live one scrolls into view once its height is known.
    Timer { id: reveal; interval: 30; onTriggered: if (cards.count > 0) window.reveal(cards.itemAt(cards.count - 1)) }
    Connections { target: study; function onChanged() { reveal.restart() } }

    Timer {
        running: page.task.kind === "quiz" && page.screen.kind !== "summary"
        interval: 1000
        repeat: true
        triggeredOnStart: true
        onTriggered: {
            page.secondsLeft = (page.task.deadline - study.now()) * 86400
            // When the time has run out, an answer ends the quiz (QUIZ.23), and this timer stops.
            if (page.secondsLeft <= 0)
                study.answer({ answer: "" })
        }
    }
}
