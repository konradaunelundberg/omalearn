// One request to Claude through the Claude Code CLI in headless mode (`claude -p`), so it runs on
// the learner's own Claude subscription. Every request asks for JSON matching a schema. The call
// is kept apart from the learner's own Claude setup: an empty working directory, no hooks,
// plugins, MCP servers or skills, and no tools beyond reading the folders it is given.
#pragma once

#include <QJsonObject>
#include <QObject>
#include <QProcess>
#include <QStringList>
#include <QTemporaryDir>

struct ClaudeRequest
{
    QString system;
    QString prompt;
    QJsonObject schema;
    QString model = "sonnet";
    /** Folders Claude may read with its Read tool; none means no tools at all. */
    QStringList readDirs;
    int timeoutMs = 20 * 60 * 1000;
};

struct ClaudeResult
{
    bool ok = false;
    bool rateLimited = false;
    bool authProblem = false;
    QJsonObject output;
    QString error;
};

class ClaudeCall : public QObject
{
    Q_OBJECT

public:
    explicit ClaudeCall(const ClaudeRequest &request, QObject *parent = nullptr);
    ~ClaudeCall() override;

    void start();

    /** `$OMALEARN_CLAUDE` (the tests' fake), else `claude` on the PATH; empty if neither. */
    static QString program();
    static bool available() { return !program().isEmpty(); }
    static QStringList arguments(const ClaudeRequest &request);
    /** Turns the CLI's `--output-format json` envelope into a result. */
    static ClaudeResult parse(int exitCode, const QByteArray &out, const QByteArray &err);

signals:
    void finished(const ClaudeResult &result);

private:
    void finish(const ClaudeResult &result);

    ClaudeRequest m_request;
    QProcess m_process;
    QTemporaryDir m_emptyDir;
    bool m_done = false;
};
