#pragma once
// v0.8: command search (Ctrl+K). Every command of the window (tool bar, drop-down groups, File
// menu) is listed with its icon and shortcut; typing filters by words, accents and case ignored,
// in the interface language and in English. Enter runs the highlighted command.

#include <QDialog>
#include <QList>
#include <QPointer>

class QAction;
class QLineEdit;
class QListWidget;

namespace silex::ui {

class CommandPalette final : public QDialog
{
    Q_OBJECT
public:
    /// Collects the commands of `window` (actions with an icon and a text) and shows the palette.
    static void open(QWidget* window);

protected:
    bool eventFilter(QObject* o, QEvent* e) override;

private:
    explicit CommandPalette(QWidget* window);
    void refill();
    void runCurrent();

    struct Entry
    {
        QPointer<QAction> action;
        QString label, shortcut, haystack;
    };
    QList<Entry> m_entries;
    QLineEdit* m_search = nullptr;
    QListWidget* m_list = nullptr;
};

}  // namespace silex::ui
