// The bridge between the window and the core: one learner, one course at a time. It hands QML
// the core's screens (spec/screens.md) and passes back what the learner did. It keeps the files:
//
//   <data>/courses/<id>.json             course packs
//   <data>/study/<id>/record.jsonl       the learner's record, append-only (spec/record-format.md)
//   <data>/study/<id>/active.json        the open task, written atomically
//
// No learning logic lives here: only storage, the order of cards on screen and graph layout.
#pragma once

#include <omalearn/runtime.h>

#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>

#include <memory>

class Study : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap screen READ screen NOTIFY changed)
    Q_PROPERTY(QVariantList cards READ cards NOTIFY changed)
    Q_PROPERTY(QVariantMap status READ status NOTIFY changed)
    Q_PROPERTY(QVariantMap graph READ graph NOTIFY changed)
    Q_PROPERTY(QString courseId READ courseId NOTIFY changed)
    // Where a course's relative media paths resolve: <data>/courses/<id>/ (spec/course-format.md).
    Q_PROPERTY(QUrl mediaBase READ mediaBase NOTIFY changed)
    Q_PROPERTY(QVariantList courses READ courses NOTIFY coursesChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
    explicit Study(const QString &dataDir, QObject *parent = nullptr);
    ~Study() override;

    /** Opens `course` (a pack or package, imported first) or else the course studied last. */
    void startup(const QString &course);

    QVariantMap screen() const { return m_screen; }
    /** The screens of the open task so far, oldest first; the last one is live. */
    QVariantList cards() const { return m_cards; }
    QVariantMap status() const { return m_status; }
    /** The topic graph laid out in rows: `nodes` [{id, title, state, row, x}], `edges` [[from, to]], `rows`, `widest`. */
    QVariantMap graph() const { return m_graph; }
    QString courseId() const { return m_courseId; }
    QUrl mediaBase() const { return QUrl::fromLocalFile(m_data + "/courses/" + m_courseId + "/"); }
    /** The packs in <data>/courses: [{id, title, topics, current}]. */
    QVariantList courses() const { return m_courses; }
    QString error() const { return m_error; }
    QString dataDir() const { return m_data; }

    Q_INVOKABLE void refreshCourses();
    Q_INVOKABLE bool openCourse(const QString &id);
    /** A course package folder or a pack file (path or file: URL): built, added to the courses and opened. */
    Q_INVOKABLE bool importCourse(const QString &path);
    /** Starts the menu's task number `index`. */
    Q_INVOKABLE void begin(int index);
    Q_INVOKABLE void answer(const QVariantMap &input);
    Q_INVOKABLE void proceed();
    /** A setting (spec/screens.md, `set`): `{goal}` (XP.24) or `{leagues}` (XP.29). */
    Q_INVOKABLE void set(const QVariantMap &input);
    Q_INVOKABLE QString markdown(const QString &text) const;
    /** Now, in days since the Unix epoch, as the command line counts them. The quiz timer reads it too. */
    Q_INVOKABLE double now() const;
    /** For the tests: moves this app's clock `days` ahead, so reviews come due and quizzes run out. */
    void setClockSkew(double days) { m_clockSkew = days; }
    /**
     * For the tests: holds this app's clock at `days` (still moved by the skew) and gives the
     * courses opened from now on the seed `seed` instead of a random one, so a session repeats.
     */
    void setFixed(double days, int seed)
    {
        m_clock = days;
        m_seed = seed;
    }
    Q_INVOKABLE void clearError();

signals:
    void changed();
    void coursesChanged();
    void errorChanged();

private:
    template <class F> void call(F &&f);
    void show(const nlohmann::json &screen);
    void save();
    bool fail(const QString &message);
    QString studyDir() const;

    QString m_data;
    QString m_courseId;
    std::unique_ptr<omalearn::Runtime> m_runtime;
    QVariantMap m_screen, m_status, m_graph;
    QVariantList m_cards, m_courses;
    QString m_error;
    double m_clockSkew = 0;
    double m_clock = -1; // the held clock, when not negative
    int m_seed = -1;      // the fixed seed, when not negative
};
