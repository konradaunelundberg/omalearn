import QtQuick
import QtQuick.Controls

// The course as a layered graph: each topic sits below the topics it builds on. From the menu a
// learned topic opens in reference mode (LES.27, G-LES.10). A topic of the course not yet learned
// takes a gravity mark, or loses it, on a click (SEL.27); the core keeps the marks and refuses a
// sixth.
Column {
    id: page
    spacing: 16
    readonly property var graph: study.graph
    readonly property var nodes: graph.nodes || []
    readonly property int nodeWidth: 128
    readonly property int nodeHeight: 42
    readonly property int step: nodeWidth + 14
    readonly property int rowStep: nodeHeight + 46
    readonly property int learned: nodes.filter(n => n.state === "learned" || n.state === "mastered").length

    function primary() { window.go("study") }
    function back() { window.go("study") }
    function sideways(direction) { view.flick(direction * 1400, 0) }
    readonly property bool canRead: study.screen.kind === "menu"
    // SEL.27: the course the learner is in, its own topics and its gravity marks.
    readonly property var current: study.status.enrolled ? (study.status.courses || []).find(c => c.enrolled) || null : null
    readonly property var marks: current ? current.gravity || [] : []
    function marked(id) { return marks.indexOf(id) >= 0 }
    function markable(node) {
        return !!current && (current.topics || []).indexOf(node.id) >= 0 && node.state !== "learned" && node.state !== "mastered"
    }
    function mark(id, on) { study.set({ gravity: { topic: id, on: on } }) }
    function titleOf(id) { const n = nodes.find(n => n.id === id); return n ? n.title : id }
    function read(node) {
        window.go("study")
        study.answer({ reference: node.id })
    }

    // REP.27: a learned topic is shaded by its progress towards mastery, light to dark.
    function fill(state, progress) {
        if (typeof progress === "number")
            return Qt.alpha(theme.accent, 0.2 + 0.8 * progress)
        return state === "mastered" ? theme.accent : state === "learned" ? Qt.alpha(theme.accent, 0.45) : theme.surface
    }
    function dark(state, progress) { return typeof progress === "number" ? progress >= 0.6 : state === "mastered" }

    Kicker { text: study.status.course ? study.status.course.title : "" }
    Text {
        text: qsTr("Overview")
        color: theme.text
        font.pixelSize: 28
        font.weight: Font.DemiBold
    }
    Text {
        width: parent.width
        text: qsTr("%1 of %2 topics learned").arg(page.learned).arg(page.nodes.length)
        color: theme.muted
        font.pixelSize: 16
    }
    Text {
        width: parent.width
        visible: page.canRead && page.learned > 0
        text: qsTr("Click a topic you have learned to read it again.")
        color: theme.muted
        font.pixelSize: 14
        wrapMode: Text.Wrap
    }
    Text {
        width: parent.width
        visible: !!page.current
        text: qsTr("Want to reach a topic sooner? Click one of this course you have not learned to mark it, up to 5: the lessons on the way to it come first.")
        color: theme.muted
        font.pixelSize: 14
        wrapMode: Text.Wrap
    }
    Flow {
        objectName: "gravityMarks"
        width: parent.width
        visible: page.marks.length > 0
        spacing: 8
        Text {
            text: qsTr("Wanted sooner:")
            color: theme.text
            font.pixelSize: 14
            height: 32
            verticalAlignment: Text.AlignVCenter
        }
        Repeater {
            model: page.marks
            Button {
                required property var modelData
                objectName: "gravityMark"
                text: qsTr("%1 · take off").arg(page.titleOf(modelData))
                onClicked: page.mark(modelData, false)
            }
        }
    }
    Rectangle {
        width: parent.width
        height: 6
        radius: 3
        color: theme.border
        Rectangle {
            width: parent.width * (page.nodes.length ? page.learned / page.nodes.length : 0)
            height: parent.height
            radius: 3
            color: theme.accent
        }
    }
    Row {
        spacing: 20
        Repeater {
            model: [["mastered", qsTr("Mastered")], ["learned", qsTr("Learned")], ["in-progress", qsTr("In progress")], ["not-started", qsTr("Not started")]]
            Row {
                required property var modelData
                spacing: 8
                Rectangle {
                    width: 16; height: 16; radius: 4
                    color: page.fill(modelData[0])
                    border.color: theme.border
                }
                Text { text: modelData[1]; color: theme.muted; font.pixelSize: 14 }
            }
        }
    }
    Text {
        width: parent.width
        text: qsTr("A learned topic darkens as its reviews take it towards mastery.")
        color: theme.muted
        font.pixelSize: 14
        wrapMode: Text.Wrap
    }

    Flickable {
        id: view
        width: parent.width
        height: (page.graph.rows || 1) * page.rowStep
        contentWidth: plane.width
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        flickableDirection: Flickable.HorizontalFlick
        contentX: Math.max(0, (contentWidth - width) / 2)
        ScrollBar.horizontal: ScrollBar {}

        Item {
            id: plane
            width: Math.max(view.width, (page.graph.widest || 1) * page.step + 40)
            height: view.height
            readonly property real middle: width / 2

            function nodeLeft(n) { return middle + n.x * page.step - page.nodeWidth / 2 }
            function nodeTop(n) { return n.row * page.rowStep }

            Canvas {
                id: edges
                anchors.fill: parent
                onPaint: {
                    const ctx = getContext("2d")
                    ctx.reset()
                    ctx.strokeStyle = theme.muted
                    ctx.fillStyle = theme.muted
                    ctx.globalAlpha = 0.5
                    ctx.lineWidth = 1.2
                    for (const e of (page.graph.edges || [])) {
                        const a = page.nodes[e[0]], b = page.nodes[e[1]]
                        const x1 = plane.nodeLeft(a) + page.nodeWidth / 2, y1 = plane.nodeTop(a) + page.nodeHeight
                        const x2 = plane.nodeLeft(b) + page.nodeWidth / 2, y2 = plane.nodeTop(b) - 4
                        const bend = (y2 - y1) / 2
                        ctx.beginPath()
                        ctx.moveTo(x1, y1)
                        ctx.bezierCurveTo(x1, y1 + bend, x2, y2 - bend, x2, y2)
                        ctx.stroke()
                        ctx.beginPath()
                        ctx.moveTo(x2, y2 + 4)
                        ctx.lineTo(x2 - 4, y2 - 3)
                        ctx.lineTo(x2 + 4, y2 - 3)
                        ctx.closePath()
                        ctx.fill()
                    }
                }
                Connections {
                    target: study
                    function onChanged() { edges.requestPaint() }
                }
                Connections {
                    target: theme
                    function onChanged() { edges.requestPaint() }
                }
                onWidthChanged: requestPaint()
            }

            Repeater {
                model: page.nodes
                Rectangle {
                    required property var modelData
                    x: plane.nodeLeft(modelData)
                    y: plane.nodeTop(modelData)
                    width: page.nodeWidth
                    height: page.nodeHeight
                    radius: theme.radius
                    color: page.fill(modelData.state, modelData.progress)
                    readonly property bool marked: page.marked(modelData.id)
                    readonly property bool markable: page.markable(modelData)
                    border.color: modelData.state === "not-started" && !marked ? theme.border : theme.accent
                    border.width: marked ? 3 : modelData.state === "in-progress" ? 2 : 1
                    readonly property bool full: page.dark(modelData.state, modelData.progress)
                    Text {
                        anchors { fill: parent; margins: 6 }
                        text: modelData.title
                        color: parent.full ? theme.accentText : modelData.state === "not-started" ? theme.muted : theme.text
                        font.pixelSize: 13
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        wrapMode: Text.Wrap
                        elide: Text.ElideRight
                        maximumLineCount: 2
                    }
                    ToolTip.visible: hover.containsMouse
                    ToolTip.text: (typeof modelData.progress === "number"
                                   ? qsTr("%1 · %2% of the way to mastery").arg(modelData.title).arg(Math.round(modelData.progress * 100))
                                   : modelData.title) + (readable ? " · " + qsTr("click to read it") : "")
                                  + (marked ? " · " + qsTr("wanted sooner") : "")
                                  + (markable ? " · " + (marked ? qsTr("click to take the mark off") : qsTr("click to want it sooner")) : "")
                    readonly property bool readable: page.canRead && (modelData.state === "learned" || modelData.state === "mastered")
                    MouseArea {
                        id: hover
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: parent.readable || parent.markable ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onClicked: {
                            if (parent.readable)
                                page.read(modelData)
                            else if (parent.markable)
                                page.mark(modelData.id, !parent.marked) // SEL.27
                        }
                    }
                }
            }
        }
    }
}
