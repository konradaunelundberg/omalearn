import QtQuick
import QtQuick.Controls

// The course's tasks, best first. Enter starts the first; a digit starts that one.
Column {
    id: page
    spacing: 16
    readonly property var tasks: study.screen.tasks || []
    readonly property var status: study.status

    // Enter in the goal field sets the goal rather than starting a task.
    function primary() { if (goalField.activeFocus) setGoal(); else if (tasks.length > 0) study.begin(0) }
    function setGoal() { study.set({ goal: Number(goalField.text) }); goalField.focus = false }
    function digit(i) { if (i < tasks.length) study.begin(i) }
    function letter(c) {}
    function back() {}
    /** A local day number (days from 1970-01-01) as a date in the interface language. */
    function dateOf(day) {
        const d = new Date(day * 86400000)
        return new Date(d.getUTCFullYear(), d.getUTCMonth(), d.getUTCDate()).toLocaleDateString(Qt.locale(), Locale.LongFormat)
    }

    /** A moment (days from 1970-01-01, UTC) as its local date in the interface language. */
    function momentDate(at) {
        return new Date(at * 86400000).toLocaleDateString(Qt.locale(), Locale.LongFormat)
    }

    function label(task) {
        switch (task.kind) {
        case "placement": return task.refresher ? qsTr("Refresher test") : qsTr("Find out where I should start")
        case "quiz": return task.retake ? qsTr("Quiz retake") : qsTr("Quiz")
        case "multistep": return task.title
        // QUIZ.40, QUIZ.41, QUIZ.45: a course exam, or its retake.
        case "exam": return task.exam === "final" ? (task.retake ? qsTr("Final exam retake") : qsTr("Final exam"))
                                                  : (task.retake ? qsTr("Midterm exam retake") : qsTr("Midterm exam"))
        // QUIZ.48: a practice test of the course.
        case "practice": return qsTr("Practice test")
        case "lesson":
        case "review": return task.topicTitle
        }
        return task.title
    }
    function detail(task) {
        switch (task.kind) {
        // XP.4-7: the effort shown is the XP; QUIZ.17: a quiz's time limit.
        case "placement": return task.refresher
                                 ? qsTr("A short test on what you have learned, to bring your place up to date. You get no answers along the way.")
                                 : qsTr("A short test, usually 10–30 questions. You get no answers along the way.")
        case "lesson": return (task.remedial ? qsTr("Lesson again") : qsTr("Lesson")) + " · " + qsTr("%1 XP").arg(task.xp || 0)
        // REP.7: a review of another course names it.
        // SEL.30: an early review, while test-prep mode is on.
        case "review": return (task.remedial ? qsTr("Extra review") : task.early ? qsTr("Early review") : qsTr("Review"))
                              + " · " + qsTr("%1 XP").arg(task.xp || 0)
                              + (task.courseTitle ? " · " + qsTr("from %1").arg(task.courseTitle) : "")
        case "quiz": return qsTr("Timed · %n question(s) · about %1 min", "", task.questions).arg(Math.round(task.minutes || 0))
                     + " · " + qsTr("%1 XP").arg(task.xp || 0)
        // QUIZ.42: timed like a quiz; QUIZ.43: started only inside its window.
        case "exam": return qsTr("Timed · %n question(s) · about %1 min", "", task.questions).arg(Math.round(task.minutes || 0))
                     + " · " + qsTr("%1 XP").arg(task.xp || 0)
                     + (task.startable === false && task.window
                        ? " · " + qsTr("can be started from %1 to %2").arg(momentDate(task.window.from)).arg(momentDate(task.window.until))
                        : "")
        // QUIZ.49: timed by the course's mark; QUIZ.50: it estimates a score, with no pass or retake.
        case "practice": return qsTr("Timed · %n question(s) · about %1 min", "", task.questions).arg(Math.round(task.minutes || 0))
                         + " · " + qsTr("%1 XP").arg(task.xp || 0)
        // CONT.43, CONT.49: one longer task in steps; a required one counts toward finishing the course.
        case "multistep": return (task.required ? qsTr("Required multistep task") : qsTr("Multistep task"))
                                 + " · " + qsTr("%n question(s)", "", task.questions) + " · " + qsTr("%1 XP").arg(task.xp || 0)
        }
        return ""
    }

    Kicker { text: page.status.course ? page.status.course.title : "" }
    Text {
        width: parent.width
        text: page.tasks.length === 0 ? qsTr("All done for now") : page.status.enrolled ? qsTr("What next?") : qsTr("Learn at your own pace")
        color: theme.text
        font.pixelSize: 30
        font.weight: Font.DemiBold
        wrapMode: Text.Wrap
    }
    Text {
        width: parent.width
        visible: !page.status.enrolled
        text: qsTr("Short lessons and questions that fit exactly where you are. What you have learned is reviewed until it sticks.")
        color: theme.muted
        font.pixelSize: 16
        wrapMode: Text.Wrap
    }
    Text {
        width: parent.width
        visible: !!page.status.enrolled
        text: qsTr("%1 of %2 topics learned").arg(page.status.learned || 0).arg((page.status.topics || []).length)
              + ((page.status.due || 0) > 0 ? " · " + qsTr("%n review(s) due", "", page.status.due) : "")
        color: theme.muted
        font.pixelSize: 16
        wrapMode: Text.Wrap
    }
    Repeater {
        // G-REP.11: another course of the learner's whose content is gone; its reviews wait for it.
        model: (page.status.graphs || []).filter(g => g.missing)
        Text {
            required property var modelData
            width: page.width
            text: qsTr("Reviews from %1 are skipped until the course is added again.").arg(modelData.title)
            color: theme.muted
            font.pixelSize: 14
            wrapMode: Text.Wrap
        }
    }
    Text {
        // XP.24: today's XP against the daily goal; XP.27: progress; XP.25: pace; XP.26: completion.
        // QUIZ.50: a course with practice tests shows the estimated score in place of progress.
        objectName: "standing"
        width: parent.width
        visible: !!page.status.enrolled
        text: qsTr("%1 of %2 XP today").arg((page.status.xp || {}).today || 0).arg((page.status.xp || {}).goal || 0)
              + " · " + (page.status.estimate === undefined
                         ? qsTr("%1% of the course").arg(Math.round((page.status.progress || 0) * 100))
                         : page.status.estimate === null ? qsTr("No estimate yet")
                         : qsTr("Estimated score %1").arg(page.status.estimate))
              + " · " + qsTr("%1 XP a weekday").arg(Math.round(page.status.pace || 0))
              + (page.status.completion !== null && page.status.completion !== undefined
                 ? " · " + qsTr("done around %1").arg(page.dateOf(page.status.completion))
                 : "")
        color: theme.muted
        font.pixelSize: 16
        wrapMode: Text.Wrap
    }
    Row {
        // XP.24: the daily goal is a setting; the core checks it.
        visible: !!page.status.enrolled
        spacing: 10
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("Daily goal")
            color: theme.muted
            font.pixelSize: 16
        }
        TextField {
            id: goalField
            objectName: "goalField"
            width: 80
            text: String((page.status.xp || {}).goal || "")
            inputMethodHints: Qt.ImhDigitsOnly
            onAccepted: page.setGoal()
        }
        Button {
            text: qsTr("Set goal")
            onClicked: page.setGoal()
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            visible: !!(page.status.xp || {}).goalMet
            text: qsTr("Goal met today")
            color: theme.accent
            font.pixelSize: 16
        }
    }
    Column {
        // XP.29-31: the league's tier and this week's leaderboard, or the way back in.
        readonly property var league: page.status.league || {}
        id: leagueBox
        visible: !!page.status.enrolled && page.status.league !== undefined
        width: parent.width
        spacing: 6
        Text {
            text: leagueBox.league.takingPart ? qsTr("League, tier %1").arg(leagueBox.league.tier)
                                              : qsTr("Not in a league (tier %1 kept)").arg(leagueBox.league.tier)
            color: theme.text
            font.pixelSize: 16
            font.weight: Font.Medium
        }
        Repeater {
            model: leagueBox.league.leaderboard || []
            Text {
                required property var modelData
                text: modelData.rank + ". " + (modelData.you ? qsTr("You") : (modelData.name || "–"))
                      + " · " + qsTr("%1 XP").arg(modelData.weekXp)
                color: modelData.you ? theme.accent : theme.muted
                font.pixelSize: 15
            }
        }
        Button {
            text: leagueBox.league.takingPart ? qsTr("Leave leagues") : qsTr("Join leagues")
            onClicked: study.set({ leagues: !leagueBox.league.takingPart })
        }
    }
    Column {
        // GRAPH.37, GRAPH.38: the package's courses, one of them the learner's; GRAPH.40: its
        // holistic mode; SEL.29: test-prep mode of each course the learner could choose. The core
        // says which can be chosen and refuses the rest.
        readonly property var courses: page.status.courses || []
        readonly property var current: courses.find((c) => c.enrolled) || null
        id: courseBox
        visible: courses.length > 1 || !!page.status.enrolled
        width: parent.width
        spacing: 6
        Text {
            text: qsTr("Courses")
            color: theme.text
            font.pixelSize: 16
            font.weight: Font.Medium
        }
        Repeater {
            model: courseBox.courses
            Row {
                required property var modelData
                spacing: 10
                Text {
                    objectName: "courseRow"
                    anchors.verticalCenter: parent.verticalCenter
                    text: modelData.title
                          + (modelData.enrolled ? " · " + qsTr("studying now") : "")
                          + (modelData.complete ? " · " + qsTr("finished") : "")
                          // SEL.31: the review period before the final exam.
                          + (modelData.exams && modelData.exams.reviewPeriod ? " · " + qsTr("review period before the final exam") : "")
                          + (modelData.promotionOnly && !modelData.enrolled ? " · " + qsTr("reached by finishing the one before") : "")
                    color: modelData.enrolled ? theme.accent : theme.muted
                    font.pixelSize: 15
                }
                Button {
                    visible: !modelData.enrolled && !modelData.promotionOnly
                    text: qsTr("Study this course")
                    onClicked: study.set({ course: modelData.id })
                }
                CheckBox {
                    objectName: "testPrepSwitch"
                    visible: !!page.status.enrolled && (modelData.enrolled || !modelData.promotionOnly)
                    text: qsTr("Test prep: stay in this course and review all of it")
                    checked: !!modelData.testPrep
                    onToggled: study.set({ testPrep: { course: modelData.id, on: checked } })
                }
                CheckBox {
                    objectName: "finalExamSwitch"
                    // QUIZ.39, QUIZ.46: the course ends in a final exam after a review period.
                    visible: !!page.status.enrolled && modelData.enrolled
                    text: qsTr("Final exam: end the course with a review period and an exam")
                    checked: !!modelData.exams && modelData.exams.final
                    onToggled: study.set({ exams: { course: modelData.id, final: checked } })
                }
                Button {
                    objectName: "refresherButton"
                    // PLACE.36: the learner asks for a refresher on the course; it goes on the menu.
                    visible: !!page.status.enrolled && modelData.enrolled && !page.status.placing
                    text: qsTr("Take a refresher test")
                    onClicked: study.set({ refresher: true })
                }
                Button {
                    id: cleanSlateButton
                    objectName: "cleanSlateButton"
                    // PLACE.38: the learner asks for a clean slate on the course, and confirms it below.
                    visible: !!page.status.enrolled && modelData.enrolled && !cleanSlateConfirm.visible
                    text: qsTr("Start over with a clean slate…")
                    onClicked: cleanSlateConfirm.visible = true
                }
                Row {
                    id: cleanSlateConfirm
                    objectName: "cleanSlateConfirm"
                    visible: false
                    spacing: 10
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 360
                        wrapMode: Text.WordWrap
                        text: qsTr("This forgets everything that counts as learned in this course and the courses that share its topics, with their reviews and unfinished tasks. Your XP is kept. Then a placement test finds where to start.")
                        color: theme.text
                        font.pixelSize: 14
                    }
                    Button {
                        objectName: "cleanSlateYes"
                        text: qsTr("Wipe and start again")
                        onClicked: {
                            cleanSlateConfirm.visible = false
                            study.set({ cleanSlate: true })
                        }
                    }
                    Button {
                        objectName: "cleanSlateNo"
                        text: qsTr("Cancel")
                        onClicked: cleanSlateConfirm.visible = false
                    }
                }
            }
        }
        CheckBox {
            objectName: "holisticSwitch"
            visible: !!courseBox.current && courseBox.current.holisticAllowed && !!page.status.enrolled
            text: qsTr("Holistic mode: also learn what the courses before this one teach")
            checked: !!courseBox.current && courseBox.current.holistic
            onToggled: study.set({ holistic: checked })
        }
    }
    Text {
        width: parent.width
        visible: page.tasks.length === 0
        text: qsTr("Nothing is due. Come back later: what you learned today will be reviewed when it is about to slip.")
        color: theme.muted
        font.pixelSize: 16
        wrapMode: Text.Wrap
    }

    Item { width: 1; height: 4 }
    Repeater {
        model: page.tasks
        Rectangle {
            id: row
            required property var modelData
            required property int index
            width: page.width
            height: content.implicitHeight + 28
            radius: theme.radius
            color: index === 0 ? Qt.alpha(theme.accent, 0.12) : mouse.containsMouse ? Qt.alpha(theme.text, 0.04) : theme.surface
            border.color: index === 0 ? theme.accent : theme.border
            Text {
                id: key
                x: 18
                anchors.verticalCenter: parent.verticalCenter
                text: row.index < 9 ? row.index + 1 : ""
                color: row.index === 0 ? theme.accent : theme.muted
                font.pixelSize: 15
                font.bold: true
            }
            Column {
                id: content
                anchors { left: key.right; leftMargin: 18; right: parent.right; rightMargin: 18; verticalCenter: parent.verticalCenter }
                spacing: 4
                Text {
                    width: parent.width
                    text: page.label(row.modelData)
                    color: theme.text
                    font.pixelSize: 18
                    font.weight: Font.Medium
                    wrapMode: Text.Wrap
                }
                Text {
                    width: parent.width
                    text: page.detail(row.modelData)
                    color: theme.muted
                    font.pixelSize: 14
                    wrapMode: Text.Wrap
                }
            }
            MouseArea {
                id: mouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: study.begin(row.index)
            }
        }
    }
}
