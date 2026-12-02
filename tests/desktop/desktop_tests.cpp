// Drives the real desktop app offscreen (QT_QPA_PLATFORM=offscreen): keys go to its window, and
// what it shows is read back from the screens it was given.
#include "app.h"

#include <QDir>
#include <QDirIterator>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QFile>
#include <QGuiApplication>
#include <QQuickItem>
#include <QTemporaryDir>
#include <QtTest>

namespace {

/**
 * The fixture course's right answers, by item id. Not the self-rated m1 and m2: they are never
 * served (CONT.38), so a question without an answer here fails the session.
 */
const QHash<QString, QString> ANSWERS{{"p1", "Red"},   {"p2", "yellow"}, {"p3", "3"}, {"p4", "Purple"},
                                      {"s1", "Green"}, {"s2", "purple"}, {"s3", "3"}, {"m3", "Orange"}};

QString kind(App &app) { return app.study().screen()["kind"].toString(); }

/** What is answered now: the item, or a stepped item's current part (CONT.27). */
QVariantMap asked(const QVariantMap &item)
{
    return item["kind"] == "stepped" ? item["parts"].toList().value(item["part"].toInt()).toMap() : item;
}

/**
 * The right answer to a question of the steps fixture, where each says its own: "Type 7." or
 * "Pick Yes.". A choice's is the option's index as shown.
 */
QVariant answerFor(const QVariantMap &item)
{
    const QVariantMap part = asked(item);
    const QString said = part["prompt"].toString().section(' ', 1, 1).chopped(1);
    if (part["kind"] == "choice")
        return part["options"].toStringList().indexOf(said);
    return said;
}

/** A source string as the program holds it: C++ and QML escapes undone. */
QString unescape(const QString &s)
{
    QString out;
    for (int i = 0; i < s.size(); ++i) {
        if (s[i] != '\\' || i + 1 == s.size()) {
            out += s[i];
            continue;
        }
        const QChar c = s[++i];
        out += c == 'n' ? QChar('\n') : c == 't' ? QChar('\t') : c;
    }
    return out;
}

QJsonObject table(const QString &language)
{
    QFile f(QString(DESKTOP_DIR) + "/i18n/" + language + ".json");
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(f.readAll()).object();
}

/** Whether an item named `name` (any item, for an empty name) is on screen, with `text`, anywhere under `item`. */
bool showing(QQuickItem *item, const QString &name, const QString &text)
{
    if (!item || !item->isVisible())
        return false;
    if ((name.isEmpty() || item->objectName() == name) && item->property("text").toString().contains(text))
        return true;
    for (QQuickItem *child : item->childItems())
        if (showing(child, name, text))
            return true;
    return false;
}

/** The visible item named `name` (any, for an empty name) whose text is exactly `text`, under `item`. */
QQuickItem *visibleItem(QQuickItem *item, const QString &name, const QString &text)
{
    if (!item || !item->isVisible())
        return nullptr;
    if ((name.isEmpty() || item->objectName() == name) && item->property("text").toString() == text)
        return item;
    for (QQuickItem *child : item->childItems())
        if (QQuickItem *found = visibleItem(child, name, text))
            return found;
    return nullptr;
}

/** Clicks the visible button with `text` under `root`; false when there is none. */
bool click(QQuickItem *root, const QString &text, const QString &name = {})
{
    QQuickItem *button = visibleItem(root, name, text);
    return button && QMetaObject::invokeMethod(button, "clicked");
}

} // namespace

class DesktopTests : public QObject
{
    Q_OBJECT

    QWindow *window = nullptr;

    void key(Qt::Key k, Qt::KeyboardModifiers m = Qt::NoModifier)
    {
        QTest::keyClick(window, k, m);
        QTest::qWait(20);
    }
    void type(const QString &text)
    {
        for (QChar c : text)
            QTest::keyClick(window, c.toLatin1());
        QTest::qWait(20);
    }

    /** Days the app's clock has been moved ahead (Study::setClockSkew). */
    double skew = 0;

    /** A day passes: the course is opened again, as after a restart, so the menu is of the new day. */
    void nextDay(App &app)
    {
        skew += 1;
        app.study().setClockSkew(skew);
        QVERIFY(app.study().openCourse(app.study().courseId()));
    }

    /**
     * One step of plain study through the app's bridge: the menu's best task (a day later when
     * the menu is empty), "I don't know" in the placement test, the right answer to every other
     * question, and on past everything else.
     */
    void step(App &app)
    {
        Study &study = app.study();
        const QVariantMap screen = study.screen();
        const QString k = screen["kind"].toString();
        if (k == "menu") {
            if (screen["tasks"].toList().isEmpty())
                nextDay(app);
            else
                study.begin(0);
        } else if (k == "placement-question") {
            study.answer({{"dontKnow", true}});
        } else if (k == "question" || k == "quiz-question") {
            study.answer({{"answer", answerFor(screen["item"].toMap())}});
        } else {
            study.proceed();
        }
        QVERIFY2(study.error().isEmpty(), qPrintable(study.error()));
    }

private slots:
    void everyStringIsTranslated()
    {
        // AGENTS.md: interface text is translated. Every tr() and qsTr() string in the desktop app
        // has a Norwegian entry, and one with a count (%n) has plural forms in English and Norwegian.
        const QJsonObject nb = table("nb"), en = table("en");
        QVERIFY(!nb.isEmpty());
        // A call whose first argument is a string literal: tr("…") or qsTr("…").
        const QRegularExpression call("\\b(?:qsTr|tr)\\(\\s*\"((?:[^\"\\\\]|\\\\.)*)\"");
        QStringList missing;
        int strings = 0;
        QDirIterator files(DESKTOP_DIR, {"*.cpp", "*.h", "*.qml"}, QDir::Files, QDirIterator::Subdirectories);
        while (files.hasNext()) {
            QFile f(files.next());
            QVERIFY(f.open(QIODevice::ReadOnly));
            const QString text = QString::fromUtf8(f.readAll());
            for (const QRegularExpressionMatch &m : call.globalMatch(text)) {
                const QString s = unescape(m.captured(1));
                ++strings;
                if (!nb.contains(s))
                    missing << QFileInfo(f).fileName() + ": " + s;
                else if (s.contains("%n") && (!nb[s].isObject() || !en[s].isObject()))
                    missing << QFileInfo(f).fileName() + ": " + s + " (no plural forms)";
            }
        }
        QVERIFY(strings > 100);
        QVERIFY2(missing.isEmpty(), qPrintable(missing.join("\n")));
    }

    void steppedQuestionAndReference()
    {
        // CONT.27: a stepped question unfolds part by part, unmarked until it ends; its feedback
        // marks every part. REV.10: a review question opens its topic's lesson and comes back.
        QTemporaryDir data;
        skew = 0;
        App app({data.path(), STEPS_DIR});
        // Which of a point's items a lesson, review or quiz asks follows the seed and the clock;
        // with some, the stepped item comes only in a quiz. So both are fixed, to ones that ask it
        // in a lesson and bring a review due, and the course is opened again with them.
        app.study().setFixed(20000.25, 0);
        QVERIFY(app.study().openCourse("test.steps"));
        window = app.window();
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QCOMPARE(app.study().courseId(), QString("test.steps"));

        bool stepped = false, referred = false;
        for (int n = 0; n < 3000 && !(stepped && referred); ++n) {
            const QVariantMap screen = app.study().screen();
            const QVariantMap item = screen["item"].toMap();
            const QString task = screen["task"].toMap()["kind"].toString();
            if (!stepped && screen["kind"] == "question" && item["kind"] == "stepped" && item["part"].toInt() == 0) {
                stepped = true;
                QCOMPARE(item["parts"].toList().size(), 1); // only the part to answer now
                QTest::qWait(100); // the number field takes the cursor
                type("2");
                key(Qt::Key_Return);
                const QVariantMap next = app.study().screen();
                QCOMPARE(next["kind"].toString(), QString("question"));
                const QVariantMap nextItem = next["item"].toMap();
                QCOMPARE(nextItem["id"], item["id"]);
                QCOMPARE(nextItem["part"].toInt(), 1);
                const QVariantMap first = nextItem["parts"].toList().value(0).toMap();
                QCOMPARE(first["response"].toString(), QString("2"));
                QVERIFY(!first.contains("correct")); // not marked before the question ends
                QCOMPARE(app.study().cards().last().toMap()["item"].toMap()["part"].toInt(), 1); // in the question's place
                const int yes = answerFor(nextItem).toInt();
                QVERIFY(yes >= 0);
                key(Qt::Key(Qt::Key_1 + yes));
                key(Qt::Key_Return);
                const QVariantMap feedback = app.study().screen();
                QCOMPARE(feedback["kind"].toString(), QString("feedback"));
                QVERIFY(feedback["correct"].toBool());
                const QVariantList parts = feedback["item"].toMap()["parts"].toList();
                QCOMPARE(parts.size(), 2);
                for (const QVariant &p : parts)
                    QVERIFY(p.toMap()["correct"].toBool());
                key(Qt::Key_Return);
            } else if (!referred && screen["kind"] == "question" && task == "review") {
                referred = true;
                QTest::qWait(100); // the answer field takes the cursor
                key(Qt::Key_Escape); // and gives it up
                key(Qt::Key_O);
                const QVariantMap reference = app.study().screen();
                QCOMPARE(reference["kind"].toString(), QString("reference"));
                QVERIFY(!reference["title"].toString().isEmpty());
                QCOMPARE(reference["points"].toList().size(), 4);
                QCOMPARE(app.study().cards().last().toMap()["kind"].toString(), QString("reference"));
                QTest::qWait(100);
                key(Qt::Key_Return); // back to the question
                QCOMPARE(kind(app), QString("question"));
                QCOMPARE(app.study().screen()["item"].toMap()["id"], item["id"]);
                QCOMPARE(app.study().cards().last().toMap()["kind"].toString(), QString("question"));
            } else {
                step(app);
            }
            if (QTest::currentTestFailed())
                return;
        }
        QVERIFY2(stepped, "no stepped question was asked");
        QVERIFY2(referred, "no review came due");
        window = nullptr;
    }

    void quizTimesOut()
    {
        // QUIZ.6: a quiz comes due after 100 XP with 5 topics learned. QUIZ.22, QUIZ.23: once its
        // time is up the app's timer ends it, and the questions not answered count as wrong.
        QTemporaryDir data;
        skew = 0;
        App app({data.path(), STEPS_DIR});
        window = app.window();
        QVERIFY(QTest::qWaitForWindowExposed(window));

        int quiz = -1;
        for (int n = 0; n < 3000 && quiz < 0; ++n) {
            const QVariantMap screen = app.study().screen();
            if (screen["kind"] == "menu") {
                const QVariantList tasks = screen["tasks"].toList();
                for (int i = 0; i < tasks.size() && quiz < 0; ++i)
                    if (tasks[i].toMap()["kind"] == "quiz")
                        quiz = i;
                if (quiz >= 0)
                    break;
            }
            step(app);
            if (QTest::currentTestFailed())
                return;
        }
        QVERIFY2(quiz >= 0, "no quiz came due");
        const int questions = app.study().screen()["tasks"].toList()[quiz].toMap()["questions"].toInt();
        QVERIFY(questions >= 2);
        app.study().begin(quiz);
        QCOMPARE(kind(app), QString("quiz-question"));
        step(app); // one right answer
        QCOMPARE(kind(app), QString("quiz-question"));
        QCOMPARE(app.study().screen()["task"].toMap()["question"].toInt(), 2);

        // The clock goes past the deadline; the app's quiz timer, ticking each second, ends it.
        const double deadline = app.study().screen()["task"].toMap()["deadline"].toDouble();
        QVERIFY(deadline > app.study().now());
        skew += deadline - app.study().now() + 1.0 / 1440;
        app.study().setClockSkew(skew);
        QTRY_COMPARE_WITH_TIMEOUT(kind(app), QString("summary"), 5000);
        const QVariantMap summary = app.study().screen();
        QVERIFY(summary["timeUp"].toBool());
        QVERIFY(!summary["passed"].toBool());
        QCOMPARE(summary["questions"].toList().size(), questions);
        QCOMPARE(summary["right"].toInt(), 1);
        window = nullptr;
    }

    void placementLessonSummary()
    {
        QTemporaryDir data;
        App app({data.path(), FIXTURE_DIR});
        window = app.window();
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QCOMPARE(app.study().courseId(), QString("test.colours"));
        QCOMPARE(kind(app), QString("menu"));

        bool placed = false, shot = false, pictured = false, triedD = false;
        QVariantMap summary;
        for (int step = 0; step < 200 && summary.isEmpty(); ++step) {
            const QVariantMap screen = app.study().screen();
            const QString k = screen["kind"].toString();
            const QVariantMap item = screen["item"].toMap();
            if (k == "menu") {
                QVERIFY(!app.study().screen()["tasks"].toList().isEmpty());
                if (placed)
                    key(Qt::Key_Return); // the best task: a lesson
                else
                    key(Qt::Key_1); // the placement test
            } else if (k == "placement-question") {
                key(Qt::Key_Escape); // out of the answer field, if it has the cursor
                key(Qt::Key_D);
            } else if (k == "placed") {
                placed = true;
                key(Qt::Key_Space);
            } else if (k == "question") {
                const QString answer = ANSWERS.value(item["id"].toString());
                QVERIFY2(!answer.isEmpty(), qPrintable(item["id"].toString()));
                if (!triedD) {
                    // LES.9, Q41: only the diagnostic has "I don't know"; D on a lesson question
                    // sends nothing, and the question stays as it was. (The first question: a
                    // lesson may pass on two typed ones, with no choice among them.)
                    triedD = true;
                    const int records = int(app.study().cards().size());
                    QTest::qWait(100); // an answer field takes the cursor
                    key(Qt::Key_Escape); // and gives it up
                    key(Qt::Key_D);
                    QCOMPARE(app.study().screen(), screen);
                    QCOMPARE(int(app.study().cards().size()), records);
                    if (item["kind"] != "choice") { // the field no longer has the cursor
                        app.study().answer({{"answer", answer}});
                        continue;
                    }
                }
                if (item["kind"] == "choice") {
                    const int i = item["options"].toStringList().indexOf(answer);
                    QVERIFY(i >= 0);
                    key(Qt::Key(Qt::Key_1 + i));
                    key(Qt::Key_Return);
                } else {
                    type(answer);
                    key(Qt::Key_Return);
                }
            } else if (k == "feedback") {
                QVERIFY2(screen["correct"].toBool(), "a right answer was marked wrong");
                QVERIFY(!screen["solution"].toString().isEmpty());
                if (!shot) {
                    shot = true;
                    QTest::qWait(400); // the scroll to the live card
                    QQuickWindow *w = app.window();
                    QVERIFY(w->grabWindow().save(SCREENSHOT));
                }
                key(Qt::Key_Return);
            } else if (k == "summary") {
                summary = screen;
            } else {
                QVERIFY2(k == "lesson-intro" || k == "example", qPrintable(k));
                if (k == "lesson-intro" && !pictured) {
                    // The primaries intro shows media/primaries.svg (embedded in the pack): its red disc is on screen.
                    pictured = true;
                    QTest::qWait(400);
                    const QImage shown = app.window()->grabWindow();
                    bool red = false;
                    for (int y = 0; y < shown.height() && !red; y += 2)
                        for (int x = 0; x < shown.width() && !red; x += 2) {
                            const QColor c = shown.pixelColor(x, y);
                            red = qAbs(c.red() - 0xd6) < 8 && qAbs(c.green() - 0x28) < 8 && qAbs(c.blue() - 0x28) < 8;
                        }
                    QVERIFY2(red, "the lesson's image is not shown");
                }
                key(Qt::Key_Return);
            }
        }
        QVERIFY(placed);
        QVERIFY(triedD);
        QVERIFY(!summary.isEmpty());
        QVERIFY(summary["passed"].toBool());
        QCOMPARE(summary["task"].toMap()["kind"].toString(), QString("lesson"));
        QVERIFY(app.study().cards().size() > 3); // the lesson's screens stack on one page

        key(Qt::Key_Return);
        QCOMPARE(kind(app), QString("menu"));
        QCOMPARE(app.study().status()["learned"].toInt(), 1);

        // XP.24: the goal is a setting the core checks; XP.29: leagues can be left and kept.
        QCOMPARE(app.study().status()["xp"].toMap()["goal"].toInt(), 40);
        app.study().set({{"goal", 0}});
        QVERIFY(!app.study().error().isEmpty());
        app.study().clearError();
        app.study().set({{"goal", 25}});
        QCOMPARE(app.study().status()["xp"].toMap()["goal"].toInt(), 25);
        QVERIFY(app.study().error().isEmpty());
        QVERIFY(app.study().status()["league"].toMap()["takingPart"].toBool());
        app.study().set({{"leagues", false}});
        QCOMPARE(app.study().status()["league"].toMap(), (QVariantMap{{"takingPart", false}, {"tier", 1}}));
        app.study().set({{"leagues", true}});
        QCOMPARE(kind(app), QString("menu"));

        // The record is the learner's: a header and an event per line, kept across a restart.
        QFile record(data.path() + "/study/test.colours/record.jsonl");
        QVERIFY(record.open(QIODevice::ReadOnly));
        const QList<QByteArray> lines = record.readAll().trimmed().split('\n');
        QVERIFY2(lines.size() > 5, qPrintable(QString::number(lines.size())));
        QVERIFY(lines.first().contains("\"record\":\"omalearn\""));
        record.close();
        window = nullptr;
    }

    /** GRAPH.37, GRAPH.38, GRAPH.40: the package's courses on the menu, holistic mode and a promotion. */
    void practiceTestStanding()
    {
        // QUIZ.47, QUIZ.50: a course with practice tests shows its estimated score in place of
        // progress, and "no estimate yet" before the first.
        QTemporaryDir data, package;
        QDir from(SEQUENCE_FIXTURE_DIR);
        QVERIFY(QDir(package.path()).mkdir("topics"));
        QDirIterator files(SEQUENCE_FIXTURE_DIR, QDir::Files, QDirIterator::Subdirectories);
        while (files.hasNext()) {
            const QString file = files.next();
            QVERIFY(QFile::copy(file, package.path() + "/" + from.relativeFilePath(file)));
        }
        QFile yaml(package.path() + "/course.yaml");
        QVERIFY(yaml.open(QIODevice::Append));
        yaml.write("practiceTest:\n  questions: 4\n  minutes: 8\n  scores: [200, 400, 600, 700, 800]\n");
        yaml.close();
        App app({data.path(), package.path()});
        window = app.window();
        QVERIFY(QTest::qWaitForWindowExposed(window));
        for (int guard = 0; guard < 40 && !app.study().status()["enrolled"].toBool(); ++guard)
            step(app);
        for (int guard = 0; guard < 40 && app.study().screen()["kind"].toString() != "menu"; ++guard)
            step(app);
        QTest::qWait(50);
        QVERIFY(app.study().status().contains("estimate"));
        QVERIFY(showing(app.window()->contentItem(), "standing", "No estimate yet"));
        QVERIFY(!showing(app.window()->contentItem(), "standing", "of the course"));
    }

    void courseSequence()
    {
        QTemporaryDir data;
        App app({data.path(), SEQUENCE_FIXTURE_DIR});
        window = app.window();
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QCOMPARE(app.study().courseId(), QString("test.sequence"));
        QTest::qWait(50);
        QVERIFY2(showing(app.window()->contentItem(), "courseRow", "Typing twos and threes"), "the courses are not shown");

        // GRAPH.38: a promotion-only course is refused; another course can be chosen.
        app.study().set({{"course", "test.sequence.three"}});
        QVERIFY(!app.study().error().isEmpty());
        app.study().clearError();
        app.study().set({{"course", "test.sequence.two"}});
        QVERIFY2(app.study().error().isEmpty(), qPrintable(app.study().error()));
        const auto enrolledIn = [&] {
            for (const QVariant &c : app.study().status()["courses"].toList())
                if (c.toMap()["enrolled"].toBool())
                    return c.toMap();
            return QVariantMap{};
        };
        QCOMPARE(enrolledIn()["id"].toString(), QString("test.sequence.two"));

        // GRAPH.40: holistic mode of the course the learner is in.
        app.study().set({{"holistic", true}});
        QVERIFY2(app.study().error().isEmpty(), qPrintable(app.study().error()));
        QVERIFY(enrolledIn()["holistic"].toBool());
        QTest::qWait(50);
        QVERIFY(showing(app.window()->contentItem(), "holisticSwitch", "Holistic"));
        app.study().set({{"holistic", false}});
        QVERIFY(!enrolledIn()["holistic"].toBool());

        // SEL.29: test-prep mode of a course the learner could choose, shown on the menu; a
        // promotion-only course is refused. Switched off again so the promotion below happens.
        app.study().set({{"testPrep", QVariantMap{{"course", "test.sequence.two"}, {"on", true}}}});
        QVERIFY2(app.study().error().isEmpty(), qPrintable(app.study().error()));
        QVERIFY(enrolledIn()["testPrep"].toBool());
        app.study().set({{"testPrep", QVariantMap{{"course", "test.sequence.three"}, {"on", true}}}});
        QCOMPARE(app.study().error(), QString("This course is reached only by finishing the one before it."));
        app.study().clearError();
        QTest::qWait(50);
        QVERIFY(showing(app.window()->contentItem(), "testPrepSwitch", "Test prep"));
        app.study().set({{"testPrep", QVariantMap{{"course", "test.sequence.two"}, {"on", false}}}});
        QVERIFY(!enrolledIn()["testPrep"].toBool());

        // QUIZ.39: the final exam is off until switched on; the switch shows on the course row.
        QVERIFY(!enrolledIn()["exams"].toMap()["final"].toBool());
        app.study().set({{"exams", QVariantMap{{"course", "test.sequence.two"}, {"final", true}}}});
        QVERIFY2(app.study().error().isEmpty(), qPrintable(app.study().error()));
        QVERIFY(enrolledIn()["exams"].toMap()["final"].toBool());
        QTest::qWait(50);
        QVERIFY(showing(app.window()->contentItem(), "finalExamSwitch", "Final exam"));
        app.study().set({{"exams", QVariantMap{{"course", "test.sequence.two"}, {"final", false}}}});
        QVERIFY(!enrolledIn()["exams"].toMap()["final"].toBool());

        // SEL.27: a gravity mark on a topic of the course, shown on the map with a way to take it
        // off; one on a topic of another course is refused.
        app.study().set({{"gravity", QVariantMap{{"topic", "threes"}, {"on", true}}}});
        QVERIFY2(app.study().error().isEmpty(), qPrintable(app.study().error()));
        QCOMPARE(enrolledIn()["gravity"].toStringList(), QStringList{"threes"});
        app.study().set({{"gravity", QVariantMap{{"topic", "zeros"}, {"on", true}}}});
        QCOMPARE(app.study().error(), QString("Only a topic of this course can be wanted sooner."));
        app.study().clearError();
        window->requestActivate();
        key(Qt::Key_M);
        QTest::qWait(100);
        QVERIFY2(showing(app.window()->contentItem(), "gravityMark", "Typing threes"), "the mark is not shown on the map");
        key(Qt::Key_Escape);
        app.study().set({{"gravity", QVariantMap{{"topic", "threes"}, {"on", false}}}});
        QVERIFY(enrolledIn()["gravity"].toStringList().isEmpty());

        // GRAPH.37: finishing the course moves the learner into the next one, and the summary says so.
        bool promoted = false;
        for (int i = 0; i < 400 && !promoted; ++i) {
            const QVariantMap screen = app.study().screen();
            if (screen.contains("promoted")) {
                QCOMPARE(screen["promoted"].toMap()["id"].toString(), QString("test.sequence.three"));
                QTest::qWait(50);
                QVERIFY2(showing(app.window()->contentItem(), "promoted", "Typing fours"), "the promotion is not shown");
                promoted = true;
            } else {
                step(app);
            }
        }
        QVERIFY(promoted);
        QCOMPARE(enrolledIn()["id"].toString(), QString("test.sequence.three"));

        // PLACE.36: the learner asks for a refresher from the course row; it goes on the menu,
        // first, and a second one is refused while it is there (PLACE.5).
        for (int i = 0; i < 20 && app.study().screen()["kind"].toString() != "menu"; ++i)
            step(app);
        QCOMPARE(app.study().screen()["kind"].toString(), QString("menu"));
        QTest::qWait(50);
        QVERIFY2(showing(app.window()->contentItem(), "refresherButton", "refresher"), "no way to ask for a refresher");
        app.study().set({{"refresher", true}});
        QVERIFY2(app.study().error().isEmpty(), qPrintable(app.study().error()));
        QVERIFY(app.study().status()["placing"].toBool());
        const QVariantMap first = app.study().screen()["tasks"].toList().value(0).toMap();
        QCOMPARE(first["kind"].toString(), QString("placement"));
        QVERIFY(first["refresher"].toBool());
        app.study().set({{"refresher", true}});
        QCOMPARE(app.study().error(), QString("Finish the placement test on the menu first."));
        app.study().clearError();

        // PLACE.38: a clean slate is asked for from the course row and confirmed before anything
        // is wiped; cancelling changes nothing.
        QTest::qWait(50);
        QQuickItem *root = app.window()->contentItem();
        // Learned topics of the graph, the course's foundations included (the promoted course's own
        // are not started yet).
        const auto learnedInGraph = [&app] {
            int n = 0;
            for (const QVariant &row : app.study().status()["topics"].toList()) {
                const QString state = row.toMap()["state"].toString();
                n += state == "learned" || state == "mastered" ? 1 : 0;
            }
            return n;
        };
        const int learned = learnedInGraph();
        QVERIFY(learned > 0);
        QVERIFY(!showing(root, "cleanSlateYes", "Wipe"));
        QVERIFY2(click(root, "Start over with a clean slate…", "cleanSlateButton"), "no way to ask for a clean slate");
        QTest::qWait(50);
        QVERIFY(showing(root, "cleanSlateYes", "Wipe and start again"));
        QVERIFY(click(root, "Cancel", "cleanSlateNo"));
        QTest::qWait(50);
        QVERIFY(!showing(root, "cleanSlateYes", "Wipe"));
        QCOMPARE(learnedInGraph(), learned);
        QVERIFY(click(root, "Start over with a clean slate…", "cleanSlateButton"));
        QTest::qWait(50);
        QVERIFY(click(root, "Wipe and start again", "cleanSlateYes"));
        QVERIFY2(app.study().error().isEmpty(), qPrintable(app.study().error()));
        QCOMPARE(learnedInGraph(), 0);
        QVERIFY(app.study().status()["placing"].toBool());
        const QVariantMap again = app.study().screen()["tasks"].toList().value(0).toMap();
        QCOMPARE(again["kind"].toString(), QString("placement")); // PLACE.5: a first diagnostic
        QVERIFY(!again["refresher"].toBool());
        window = nullptr;
    }

    /** CONT.42: select blanks filled by digits in turn; CONT.41: a wrong answer's note beside the solution. */
    void selectWithNotes()
    {
        QTemporaryDir data;
        App app({data.path(), SELECT_FIXTURE_DIR});
        window = app.window();
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QCOMPARE(app.study().courseId(), QString("test.select"));
        // The right option of each blank, by item id.
        const QHash<QString, QStringList> right{{"x1", {"yellow", "orange"}}, {"x2", {"blue"}}, {"x3", {"purple"}}};
        bool missed = false, noted = false, done = false;
        for (int step = 0; step < 100 && !done; ++step) {
            const QVariantMap screen = app.study().screen();
            const QString k = screen["kind"].toString();
            const QVariantMap item = screen["item"].toMap();
            if (k == "menu") {
                key(Qt::Key_1);
            } else if (k == "placement-question") {
                key(Qt::Key_D);
            } else if (k == "question") {
                QCOMPARE(item["kind"].toString(), QString("select"));
                const QVariantList blanks = item["blanks"].toList();
                const QStringList answers = right.value(item["id"].toString());
                QCOMPARE(blanks.size(), answers.size());
                for (int b = 0; b < blanks.size(); ++b) {
                    const QStringList options = blanks[b].toMap()["options"].toStringList();
                    const int i = options.indexOf(answers[b]);
                    QVERIFY(i >= 0);
                    key(Qt::Key(Qt::Key_1 + (missed ? i : 1 - i))); // the first answer wrong in every blank
                }
                missed = true;
                key(Qt::Key_Return);
                QVERIFY2(kind(app) == "feedback", qPrintable(app.study().screen()["issue"].toString()));
            } else if (k == "feedback") {
                if (!screen["correct"].toBool()) {
                    QVERIFY(!screen["misconception"].toString().isEmpty());
                    QTest::qWait(100);
                    QVERIFY2(showing(app.window()->contentItem(), "misconception", screen["misconception"].toString()), "the note is not shown");
                    noted = true;
                } else {
                    QVERIFY(!screen.contains("misconception"));
                }
                key(Qt::Key_Return);
            } else if (k == "summary") {
                done = true;
            } else {
                key(Qt::Key_Return);
            }
        }
        QVERIFY(noted);
        QVERIFY(done);
        window = nullptr;
    }

    /**
     * Whole multistep runs through the app's keys: an optional one failed (done all the same,
     * CONT.46), then the required one failed, which says it comes back and does, from its first
     * question, and passed (CONT.49, CONT.52). Each shows its situation first and above every
     * question, a step counter, and the lesson to open (CONT.43, CONT.44).
     */
    void multistepRuns()
    {
        QTemporaryDir data;
        skew = 0;
        App app({data.path(), MULTISTEP_FIXTURE_DIR});
        window = app.window();
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QCOMPARE(app.study().courseId(), QString("test.multistep"));
        QQuickItem *root = app.window()->contentItem();

        struct Run
        {
            QString id;
            QList<int> misses;
            bool passed;
        };
        const QList<Run> runs{{"warmup", {1}, false}, {"final", {1, 2}, false}, {"final", {}, true}};
        for (const Run &run : runs) {
            // Plain study, a day at a time, until the multistep is on the menu.
            QVariantMap offer;
            int index = -1;
            for (int n = 0; n < 3000 && index < 0; ++n) {
                const QVariantMap screen = app.study().screen();
                if (screen["kind"] == "menu") {
                    const QVariantList tasks = screen["tasks"].toList();
                    int other = -1;
                    for (int i = 0; i < tasks.size(); ++i) {
                        if (tasks[i].toMap()["kind"] == "multistep") {
                            index = i;
                            offer = tasks[i].toMap();
                        } else if (other < 0) {
                            other = i;
                        }
                    }
                    if (index >= 0)
                        break;
                    if (other < 0)
                        nextDay(app);
                    else
                        app.study().begin(other);
                } else {
                    step(app);
                }
                if (QTest::currentTestFailed())
                    return;
            }
            QVERIFY2(index >= 0, "no multistep came");
            QVERIFY(index < 9);
            QCOMPARE(offer["id"].toString(), run.id);
            const bool required = offer["required"].toBool();
            const int questions = offer["questions"].toInt();
            QTest::qWait(100);
            QVERIFY(showing(root, "", offer["title"].toString()));
            QVERIFY(showing(root, "", required ? "Required multistep task" : "Multistep task"));
            QVERIFY(showing(root, "", QString("%1 questions").arg(questions)));

            key(Qt::Key(Qt::Key_1 + index));
            QCOMPARE(kind(app), QString("multistep-context"));
            const QString context = app.study().screen()["context"].toString();
            QVERIFY(!context.isEmpty());
            QTest::qWait(100);
            QVERIFY(showing(root, "", "The situation"));
            QVERIFY(showing(root, "", context));
            key(Qt::Key_Return);

            int asked = 0;
            for (int n = 0; n < 50 && kind(app) != "summary"; ++n) {
                const QVariantMap screen = app.study().screen();
                if (screen["kind"] != "question") {
                    QCOMPARE(screen["kind"].toString(), QString("feedback"));
                    QVERIFY(!screen["solution"].toString().isEmpty());
                    key(Qt::Key_Return);
                    continue;
                }
                const QVariantMap task = screen["task"].toMap();
                QCOMPARE(task["kind"].toString(), QString("multistep"));
                QCOMPARE(task["question"].toInt(), asked + 1); // CONT.44, CONT.52: in order, from the first
                QCOMPARE(screen["context"].toString(), context);
                QTest::qWait(100); // the answer field takes the cursor
                QVERIFY(showing(root, "", QString("question %1 of %2").arg(asked + 1).arg(questions)));
                const QVariantMap item = screen["item"].toMap();
                if (asked == 0) {
                    // CONT.44, REV.10: the linked topic's lesson, and back to the same question.
                    key(Qt::Key_Escape);
                    key(Qt::Key_O);
                    QCOMPARE(kind(app), QString("reference"));
                    QTest::qWait(100);
                    key(Qt::Key_Return);
                    QCOMPARE(kind(app), QString("question"));
                    QCOMPARE(app.study().screen()["item"].toMap()["id"], item["id"]);
                    QTest::qWait(100);
                }
                const bool right = !run.misses.contains(asked);
                const QVariant answer = answerFor(item);
                if (item["kind"] == "choice") {
                    const int i = right ? answer.toInt() : (answer.toInt() + 1) % int(item["options"].toList().size());
                    key(Qt::Key(Qt::Key_1 + i));
                } else {
                    type(right ? answer.toString() : QString("999"));
                }
                key(Qt::Key_Return);
                QCOMPARE(kind(app), QString("feedback"));
                QCOMPARE(app.study().screen()["correct"].toBool(), right);
                ++asked;
            }
            QCOMPARE(asked, questions); // CONT.44: every question is asked
            const QVariantMap summary = app.study().screen();
            QCOMPARE(summary["kind"].toString(), QString("summary"));
            QCOMPARE(summary["passed"].toBool(), run.passed);
            QTest::qWait(100);
            QCOMPARE(showing(root, "", "You can take it again later, from the start."), required && !run.passed);
            key(Qt::Key_Return);
            QCOMPARE(kind(app), QString("menu"));
        }
        QVERIFY(app.study().status()["complete"].toBool()); // CONT.49, GRAPH.37
        window = nullptr;
    }

    void lessonAsides()
    {
        // LES.27, GRAPH.15: a lesson lists the topics it builds on, each opened in reference mode
        // and closed again; LES.9: its look-back; LES.28: a flag, kept in the record. G-LES.10: a
        // learned topic is read from the map. None of it moves the lesson on.
        QTemporaryDir data;
        skew = 0;
        App app({data.path(), FIXTURE_DIR});
        window = app.window();
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QQuickItem *root = app.window()->contentItem();
        Study &study = app.study();
        // Plain study of the colours course: its right answers (ANSWERS), and on past the rest.
        const auto colours = [&] {
            const QVariantMap s = study.screen();
            const QVariantMap item = s["item"].toMap();
            if (s["kind"] != "question" && s["kind"] != "quiz-question")
                return step(app);
            const QString answer = ANSWERS.value(item["id"].toString());
            study.answer({{"answer", item["kind"] == "choice" ? QVariant(item["options"].toStringList().indexOf(answer))
                                                              : QVariant(answer)}});
        };
        for (int n = 0; n < 200; ++n) {
            const QVariantMap s = study.screen();
            if (s["kind"] == "question" && !s["task"].toMap()["prerequisites"].toList().isEmpty())
                break;
            colours();
            if (QTest::currentTestFailed())
                return;
        }
        const QVariantMap question = study.screen();
        QCOMPARE(question["kind"].toString(), QString("question"));
        const QVariantMap first = question["task"].toMap()["prerequisites"].toList().value(0).toMap();
        const int cards = int(study.cards().size());
        QTest::qWait(100);

        QVERIFY(click(root, first["title"].toString(), "prerequisite"));
        QCOMPARE(kind(app), QString("reference"));
        QCOMPARE(study.screen()["topic"], first["topic"]);
        QCOMPARE(int(study.cards().size()), cards + 1); // below the question
        QTest::qWait(100);
        key(Qt::Key_Escape);
        key(Qt::Key_Return); // back
        QCOMPARE(study.screen()["item"], question["item"]);
        QCOMPARE(int(study.cards().size()), cards);

        QVERIFY(click(root, "Look back"));
        QCOMPARE(kind(app), QString("look-back"));
        QVERIFY(showing(root, "", "Looking back"));
        QTest::qWait(100);
        key(Qt::Key_Return);
        QCOMPARE(study.screen()["item"], question["item"]);
        QCOMPARE(int(study.cards().size()), cards);

        QVERIFY(click(root, "Flag something"));
        QTest::qWait(50);
        QQuickItem *words = visibleItem(root, "longAnswer", "");
        QVERIFY(words);
        words->setProperty("text", "The colours could have pictures.");
        QVERIFY(click(root, "Send"));
        QVERIFY2(study.error().isEmpty(), qPrintable(study.error()));
        QCOMPARE(study.screen()["item"], question["item"]);
        QVERIFY(showing(root, "", "The authors will read it."));
        QFile record(data.path() + "/study/test.colours/record.jsonl");
        QVERIFY(record.open(QIODevice::ReadOnly));
        const QList<QByteArray> lines = record.readAll().trimmed().split('\n');
        const QJsonObject flag = QJsonDocument::fromJson(lines.last()).object();
        QCOMPARE(flag["type"].toString(), QString("flag"));
        QCOMPARE(flag["text"].toString(), QString("The colours could have pictures."));
        QCOMPARE(flag["item"].toString(), question["task"].toMap()["topic"].toString() + ":question:" + question["item"].toMap()["id"].toString());

        // Finished, the lesson's topic is learned and opens from the map.
        for (int n = 0; n < 50 && kind(app) != "menu"; ++n)
            colours();
        const QString topic = question["task"].toMap()["topic"].toString();
        window->requestActivate();
        key(Qt::Key_M);
        QTest::qWait(100);
        QVERIFY(showing(root, "", "Click a topic you have learned to read it again."));
        study.answer({{"reference", topic}});
        QCOMPARE(kind(app), QString("reference"));
        study.proceed();
        QCOMPARE(kind(app), QString("menu"));
        window = nullptr;
    }

    /** REP.7, SEL.8: another course's due review on this course's menu, run and recorded there; REP.27 shading. */
    void reviewsAcrossCourses()
    {
        QTemporaryDir data;
        App app({data.path(), FIXTURE_DIR});
        window = app.window();
        QVERIFY(QTest::qWaitForWindowExposed(window));
        Study &study = app.study();
        // The colours course: placement, then its first lesson, answered from ANSWERS.
        const auto stepColours = [&] {
            const QVariantMap screen = study.screen();
            const QString k = screen["kind"].toString();
            if (k == "menu")
                study.begin(0);
            else if (k == "placement-question")
                study.answer({{"dontKnow", true}});
            else if (k == "question") {
                const QVariantMap item = screen["item"].toMap();
                const QString answer = ANSWERS.value(item["id"].toString());
                study.answer({{"answer", item["kind"] == "choice" ? QVariant(item["options"].toStringList().indexOf(answer))
                                                                  : QVariant(answer)}});
            } else
                study.proceed();
            QVERIFY2(study.error().isEmpty(), qPrintable(study.error()));
        };
        for (int i = 0; i < 200 && study.status()["learned"].toInt() == 0; ++i)
            stepColours();
        for (int i = 0; i < 20 && kind(app) != "menu"; ++i)
            stepColours();
        QCOMPARE(kind(app), QString("menu"));
        // REP.27: the learned topic is shaded on the map.
        bool shaded = false;
        for (const QVariant &n : study.graph()["nodes"].toList())
            shaded = shaded || n.toMap()["progress"].userType() == QMetaType::Double;
        QVERIFY(shaded);

        // The rectangles course, the colours course beside it.
        QVERIFY(study.importCourse(CONTRAST_FIXTURE_DIR));
        QCOMPARE(study.courseId(), QString("test.rectangles"));
        stepColours(); // its placement: "I don't know" throughout
        for (int i = 0; i < 100 && kind(app) != "menu"; ++i)
            stepColours();
        QVERIFY(study.status()["enrolled"].toBool());
        int index = -1;
        for (int day = 0; day < 10 && index < 0; ++day) {
            nextDay(app);
            const QVariantList tasks = study.screen()["tasks"].toList();
            for (int t = 0; t < tasks.size() && index < 0; ++t)
                if (tasks[t].toMap()["courseTitle"] == "Colour mixing (test course)")
                    index = t;
        }
        QVERIFY2(index >= 0, "no review from the colours course");
        QTest::qWait(50);
        QVERIFY(showing(app.window()->contentItem(), "", "from Colour mixing (test course)"));
        const qint64 size = QFileInfo(data.path() + "/study/test.colours/record.jsonl").size();
        study.begin(index);
        QCOMPARE(study.screen()["task"].toMap()["course"].toString(), QString("test.colours"));
        QTest::qWait(50);
        QVERIFY(showing(app.window()->contentItem(), "", "from Colour mixing (test course)"));
        for (int i = 0; i < 50 && kind(app) != "menu"; ++i)
            stepColours();
        QCOMPARE(kind(app), QString("menu"));
        // REP.7: written to the colours record, begun from the rectangles course.
        QFile record(data.path() + "/study/test.colours/record.jsonl");
        QVERIFY(record.open(QIODevice::ReadOnly));
        QVERIFY(record.size() > size);
        QVERIFY(record.readAll().contains("\"from\":\"test.rectangles\""));
        window = nullptr;
    }

    void reopenKeepsProgress()
    {
        QTemporaryDir data;
        {
            App app({data.path(), FIXTURE_DIR});
            window = app.window();
            QVERIFY(QTest::qWaitForWindowExposed(window));
            key(Qt::Key_Return); // the placement test: the only way into a course (PLACE.5)
            QCOMPARE(kind(app), QString("placement-question"));
        }
        App again({data.path(), {}});
        QCOMPARE(again.study().courseId(), QString("test.colours"));
        QVERIFY(kind(again) != "menu"); // the open lesson comes back
        window = nullptr;
    }

    void draftWithClaude()
    {
        QTemporaryDir data;
        App app({data.path(), {}});
        window = app.window();
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QVERIFY(app.drafter().available());
        QVERIFY(app.study().courses().isEmpty());

        app.drafter().start({}, "How the tides work");
        QTRY_VERIFY_WITH_TIMEOUT(!app.drafter().busy(), 30000);
        QCOMPARE(app.drafter().problem(), QString());
        QCOMPARE(app.study().courseId(), QString("draft.tides"));
        QCOMPARE(app.study().courses().size(), 1);
        QVERIFY(QFile::exists(data.path() + "/courses/draft.tides.json"));
        QVERIFY(QFile::exists(data.path() + "/drafts/draft.tides/course.yaml"));
        QVERIFY(!QDir(data.path() + "/drafts/job").exists());
        window = nullptr;
    }

    void draftWaitsOutUsageLimit()
    {
        QTemporaryDir data;
        qputenv("FAKE_CLAUDE_MODE", "ratelimit");
        App app({data.path(), {}});
        app.drafter().start({}, "How the tides work");
        QTRY_VERIFY_WITH_TIMEOUT(app.drafter().status().contains("usage limit"), 30000);
        QVERIFY(app.drafter().busy());
        qunsetenv("FAKE_CLAUDE_MODE");
        // The job is saved, so a restart carries on waiting rather than starting over.
        QVERIFY(QFile::exists(data.path() + "/drafts/job/job.json"));
    }
};

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    app.setApplicationName("omalearn-tests");
    DesktopTests tests;
    return QTest::qExec(&tests, argc, argv);
}

#include "desktop_tests.moc"
