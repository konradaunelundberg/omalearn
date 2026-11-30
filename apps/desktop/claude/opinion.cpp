#include "claude/opinion.h"
#include "claude/claude.h"

#include <QFile>
#include <QJsonArray>

void Opinion::ask(const QVariantMap &selfrate, int rating)
{
    const QVariantMap item = selfrate["item"].toMap();
    const QString id = item["id"].toString();
    QFile system(":/claude/opinion.md");
    system.open(QIODevice::ReadOnly);

    ClaudeRequest request;
    request.system = QString::fromUtf8(system.readAll());
    request.prompt = "QUESTION:\n" + item["prompt"].toString() + "\n\nMODEL ANSWER:\n" + selfrate["answer"].toString() +
                     "\n\nRUBRIC:\n- " + selfrate["rubric"].toStringList().join("\n- ") + "\n\nLEARNER'S ANSWER:\n" +
                     selfrate["response"].toString() + "\n\nLEARNER'S OWN RATING: " + QString::number(rating) + "\n";
    request.schema = {{"type", "object"},
                      {"properties", QJsonObject{{"rating", QJsonObject{{"type", "integer"}, {"enum", QJsonArray{1, 2, 3, 4}}}},
                                                 {"reason", QJsonObject{{"type", "string"}}}}},
                      {"required", QJsonArray{"rating", "reason"}},
                      {"additionalProperties", false}};
    request.timeoutMs = 3 * 60 * 1000;

    auto *call = new ClaudeCall(request, this);
    connect(call, &ClaudeCall::finished, this, [this, call, id](const ClaudeResult &r) {
        call->deleteLater();
        const int verdict = r.output["rating"].toInt();
        if (r.ok && verdict >= 1 && verdict <= 4)
            emit given(id, verdict, r.output["reason"].toString());
        else
            emit failed(id, r.error);
    });
    call->start();
}
