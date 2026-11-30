// The interface in the learner's language, from i18n/<language>.json: English source text to its
// translation, or to {"one", "other"} for text with a count (%n). Missing text stays English.
#pragma once

#include <QJsonObject>
#include <QTranslator>

class Translator : public QTranslator
{
public:
    /** The system's language when there is a translation for it, else English. */
    static QString systemLanguage();

    explicit Translator(const QString &language = systemLanguage());
    QString language() const { return m_language; }
    bool isEmpty() const override { return false; }
    QString translate(const char *context, const char *source, const char *disambiguation, int n) const override;

private:
    QString m_language;
    QJsonObject m_text;
};
