// A second opinion from Claude on a self-rated answer, asked in the background after the learner
// rates. The verdict goes to Runtime::secondOpinion; the learner can keep their own rating.
#pragma once

#include <QObject>
#include <QVariantMap>

class Opinion : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    /** `selfrate`: the selfrate screen (item, response, answer, rubric); `rating`: the learner's, 1-4. */
    void ask(const QVariantMap &selfrate, int rating);

signals:
    /** `rating` 1-4; for the item with id `item`. */
    void given(const QString &item, int rating, const QString &reason);
    void failed(const QString &item, const QString &error);
};
