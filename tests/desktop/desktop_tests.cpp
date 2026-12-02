// Drives the real desktop app offscreen (QT_QPA_PLATFORM=offscreen): keys go to its window, and
// what it shows is read back from the screens it was given.
#include "app.h"

#include <QDir>
#include <QFile>
#include <QGuiApplication>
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

private slots:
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
                if (!triedD && item["kind"] == "choice") { // no answer field to leave
                    // LES.9, Q41: only the diagnostic has "I don't know"; D on a lesson question
                    // sends nothing, and the question stays as it was.
                    triedD = true;
                    const int records = int(app.study().cards().size());
                    key(Qt::Key_Escape);
                    key(Qt::Key_D);
                    QCOMPARE(app.study().screen(), screen);
                    QCOMPARE(int(app.study().cards().size()), records);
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

        // The record is the learner's: a header and an event per line, kept across a restart.
        QFile record(data.path() + "/study/test.colours/record.jsonl");
        QVERIFY(record.open(QIODevice::ReadOnly));
        const QList<QByteArray> lines = record.readAll().trimmed().split('\n');
        QVERIFY2(lines.size() > 5, qPrintable(QString::number(lines.size())));
        QVERIFY(lines.first().contains("\"record\":\"omalearn\""));
        record.close();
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
