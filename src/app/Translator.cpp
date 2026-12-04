#include "Translator.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QSettings>

namespace silex::ui {

bool JsonTranslator::loadDictionary(const QString& path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return false;
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject())
        return false;
    const QJsonObject o = doc.object();
    m_map.clear();
    m_map.reserve(o.size());
    for (auto it = o.begin(); it != o.end(); ++it)
        if (const QString t = it.value().toString(); !t.isEmpty())
            m_map.insert(it.key(), t);
    return !m_map.isEmpty();
}

QString JsonTranslator::translate(const char*, const char* sourceText, const char*, int) const
{
    if (!sourceText)
        return {};
    const auto it = m_map.constFind(QString::fromUtf8(sourceText));
    return it == m_map.constEnd() ? QString() : *it;  // null = not translated: Qt keeps the source text
}

QString uiLanguage()
{
    const QString v = QSettings().value("ui/language", "auto").toString();
    if (v == "fr" || v == "en")
        return v;
    return QLocale::system().language() == QLocale::French ? "fr" : "en";
}

void setUiLanguage(const QString& lang) { QSettings().setValue("ui/language", lang); }

bool installUiTranslator(const QString& lang)
{
    if (lang != "fr")
        return true;  // English = the source texts
    auto* t = new JsonTranslator(QCoreApplication::instance());
    if (!t->loadDictionary(":/i18n/" + lang + ".json")) {
        delete t;
        return false;
    }
    return QCoreApplication::installTranslator(t);
}

}  // namespace silex::ui
