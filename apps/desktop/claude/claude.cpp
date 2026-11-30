// From minne (MIT, same authors).
#include "claude/claude.h"

#include <QFileInfo>
#include <QJsonDocument>
#include <QStandardPaths>
#include <QTimer>

ClaudeCall::ClaudeCall(const ClaudeRequest &request, QObject *parent) : QObject(parent), m_request(request)
{
    connect(&m_process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        finish(parse(status == QProcess::NormalExit ? code : -1, m_process.readAllStandardOutput(),
                     m_process.readAllStandardError()));
    });
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        ClaudeResult result;
        result.authProblem = true;
        result.error = tr("Could not start Claude Code (%1). Install it and run `claude` once to log in.").arg(program());
        finish(result);
    });
}

ClaudeCall::~ClaudeCall()
{
    if (m_process.state() != QProcess::NotRunning) {
        m_process.kill();
        m_process.waitForFinished(2000);
    }
}

QString ClaudeCall::program()
{
    const QString fake = qEnvironmentVariable("OMALEARN_CLAUDE");
    return fake.isEmpty() ? QStandardPaths::findExecutable("claude") : QFileInfo(fake).absoluteFilePath();
}

QStringList ClaudeCall::arguments(const ClaudeRequest &r)
{
    // The prompt goes in on stdin: course material easily exceeds the limit for one argument.
    QStringList args{"-p",
                     "--output-format", "json",
                     "--json-schema", QString::fromUtf8(QJsonDocument(r.schema).toJson(QJsonDocument::Compact)),
                     "--system-prompt", r.system,
                     "--model", r.model,
                     "--no-session-persistence",
                     // Keep the learner's own Claude Code setup (hooks, plugins, MCP servers,
                     // skills) out of it. `--bare` would be tidier but refuses subscription logins.
                     "--setting-sources", "project",
                     "--strict-mcp-config",
                     "--disable-slash-commands",
                     "--permission-mode", "dontAsk"};
    if (r.readDirs.isEmpty()) {
        args << "--tools" << "";
    } else {
        args << "--tools" << "Read" << "--allowedTools" << "Read";
        for (const QString &dir : r.readDirs)
            args << "--add-dir" << dir;
    }
    return args;
}

ClaudeResult ClaudeCall::parse(int exitCode, const QByteArray &out, const QByteArray &err)
{
    ClaudeResult result;
    const QJsonDocument doc = QJsonDocument::fromJson(out.trimmed());
    const QJsonObject envelope = doc.object();
    auto classify = [&](const QString &message) {
        const QString lower = message.toLower();
        const int status = envelope.value("api_error_status").toInt();
        result.rateLimited = lower.contains("usage limit") || lower.contains("rate limit") ||
                             lower.contains("rate_limit") || lower.contains("limit reached") ||
                             lower.contains("overloaded") || status == 429 || status == 529;
        result.authProblem = lower.contains("not logged in") || lower.contains("/login") ||
                             lower.contains("invalid api key") || lower.contains("authentication") || status == 401;
    };
    const QString both = QString::fromUtf8(out + "\n" + err);

    if (!doc.isObject()) {
        result.error = QString::fromUtf8(err.isEmpty() ? out : err).trimmed().left(600);
        if (result.error.isEmpty())
            result.error = tr("Claude exited with code %1 and no output.").arg(exitCode);
        classify(both);
        return result;
    }
    if (envelope.value("is_error").toBool() || envelope.value("subtype").toString() != "success") {
        result.error = envelope.value("result").toString();
        if (result.error.isEmpty())
            result.error = envelope.value("subtype").toString();
        classify(result.error + " " + both);
        return result;
    }
    QJsonValue structured = envelope.value("structured_output");
    if (!structured.isObject()) // older CLIs put the JSON in `result` as text
        structured = QJsonDocument::fromJson(envelope.value("result").toString().toUtf8()).object();
    if (!structured.isObject() || structured.toObject().isEmpty()) {
        result.error = tr("Claude answered without the structured output that was asked for.");
        return result;
    }
    result.ok = true;
    result.output = structured.toObject();
    return result;
}

void ClaudeCall::start()
{
    m_process.setProgram(program());
    m_process.setArguments(arguments(m_request));
    m_process.setWorkingDirectory(m_emptyDir.path());
    m_process.start();
    m_process.write(m_request.prompt.toUtf8());
    m_process.closeWriteChannel();
    QTimer::singleShot(m_request.timeoutMs, this, [this] {
        if (m_done)
            return;
        m_process.kill();
        ClaudeResult result;
        result.error = tr("Claude took too long and was stopped.");
        finish(result);
    });
}

void ClaudeCall::finish(const ClaudeResult &result)
{
    if (m_done)
        return;
    m_done = true;
    emit finished(result);
}
