// Drafting a course package from the learner's material with Claude, in the background. The
// draft is checked with the core's validate(); its issues go back to Claude for another try. A
// valid draft is built into a pack and added to the courses. The job lives on disk
// (<data>/drafts/job), so it carries on after a restart and waits out usage limits.
#pragma once

#include "claude/claude.h"

#include <omalearn/course.h>

#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QTimer>

class Drafter : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool available READ available CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(QString problem READ problem NOTIFY changed)

public:
    /** `dataDir` holds courses/ and drafts/. Picks up a job left from an earlier run. */
    explicit Drafter(const QString &dataDir, QObject *parent = nullptr);

    bool available() const { return ClaudeCall::available(); }
    bool busy() const { return !m_job.isEmpty(); }
    QString status() const { return m_status; }
    QString problem() const { return m_problem; }

    /** Files and folders (paths or file: URLs) and what the learner wants to learn; either may be empty. */
    Q_INVOKABLE void start(const QStringList &paths, const QString &goal);
    Q_INVOKABLE void cancel();

    /** Problems with a drafted package: the core's errors, plus files outside the layout and topics not marked as drafted by AI. */
    static QStringList check(const omalearn::PackageFiles &files);

signals:
    void changed();
    /** A course was added: its id, with the pack in <data>/courses/<id>.json. */
    void drafted(const QString &courseId);

private:
    QString jobDir() const;
    void save();
    void ingest();
    void attempt();
    void finished(const ClaudeResult &result);
    void install(const omalearn::PackageFiles &files);
    void fail(const QString &problem);
    void setStatus(const QString &status);
    void waitUntil(qint64 msecsSinceEpoch);

    QString m_data;
    QJsonObject m_job; // goal, paths, attempt, waits, notBefore, issues, previous; empty when idle
    QString m_status, m_problem;
    QPointer<ClaudeCall> m_call;
    QTimer m_timer;
};
