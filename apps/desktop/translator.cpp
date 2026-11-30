#include "translator.h"

#include <QFile>
#include <QJsonDocument>
#include <QLocale>

QString Translator::systemLanguage()
{
    for (const QString &tag : QLocale::system().uiLanguages()) {
        const QString code = tag.section('-', 0, 0).section('_', 0, 0).toLower();
        if (code == "nb" || code == "no" || code == "nn") // Norwegian is written in bokmål here
            return "nb";
        if (QFile::exists(":/i18n/" + code + ".json"))
            return code;
    }
    return "en";
}

Translator::Translator(const QString &language) : m_language(language)
{
    QFile f(":/i18n/" + language + ".json");
    if (f.open(QIODevice::ReadOnly))
        m_text = QJsonDocument::fromJson(f.readAll()).object();
}

QString Translator::translate(const char *, const char *source, const char *, int n) const
{
    const QJsonValue v = m_text.value(QString::fromUtf8(source));
    if (v.isString())
        return v.toString();
    if (v.isObject())
        return v[n == 1 ? "one" : "other"].toString();
    return {};
}
