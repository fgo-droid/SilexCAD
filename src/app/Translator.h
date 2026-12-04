#pragma once
// v0.8: user interface translation without Qt Linguist tools. The dictionaries are plain JSON
// objects "English source text" -> "translation" (resources/i18n/<lang>.json, embedded as Qt
// resources under :/i18n/), produced and checked with tools/i18n/extract_tr.py.
// Every tr() / QObject::tr() call goes through the installed translator; %n plurals are still
// substituted by Qt after the lookup.

#include <QHash>
#include <QString>
#include <QTranslator>

namespace silex::ui {

class JsonTranslator final : public QTranslator
{
public:
    using QTranslator::QTranslator;

    /// Loads a dictionary file (resource path or file path). False when missing or invalid.
    bool loadDictionary(const QString& path);
    int size() const { return int(m_map.size()); }

    QString translate(const char* context, const char* sourceText, const char* disambiguation = nullptr,
                      int n = -1) const override;
    bool isEmpty() const override { return m_map.isEmpty(); }

private:
    QHash<QString, QString> m_map;
};

/// Language of the user interface: QSettings "ui/language" = "fr" | "en" | "auto" (system locale).
QString uiLanguage();
void setUiLanguage(const QString& lang);  ///< takes effect at the next start
/// Installs the translator of `lang` ("fr"; "en" = the source texts, nothing to install).
bool installUiTranslator(const QString& lang);

}  // namespace silex::ui
