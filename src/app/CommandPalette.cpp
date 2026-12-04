#include "CommandPalette.h"

#include <QAction>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QRegularExpression>
#include <QSet>
#include <QTimer>
#include <QVBoxLayout>

namespace silex::ui {

namespace {

/// Lower case without accents: "Congé" and "conge" match.
QString fold(const QString& s)
{
    QString d = s.normalized(QString::NormalizationForm_D).toLower();
    d.remove(QRegularExpression("[\\x{0300}-\\x{036f}]"));
    return d;
}

QString shortcutOf(const QAction* a)
{
    if (!a->shortcut().isEmpty())
        return a->shortcut().toString(QKeySequence::NativeText);
    const QString t = a->text();
    if (const int tab = t.indexOf('\t'); tab >= 0)
        return t.mid(tab + 1);
    static const QRegularExpression inParens("\\(([^()]+)\\)\\s*$");
    if (const auto m = inParens.match(a->toolTip()); m.hasMatch())
        return m.captured(1);
    return {};
}

}  // namespace

void CommandPalette::open(QWidget* window)
{
    auto* p = new CommandPalette(window);
    p->setAttribute(Qt::WA_DeleteOnClose);
    const QRect g = window->geometry();
    p->resize(std::min(560, g.width() - 40), 420);
    p->move(g.center().x() - p->width() / 2, g.top() + 90);
    p->show();
    p->m_search->setFocus();
}

CommandPalette::CommandPalette(QWidget* window) : QDialog(window, Qt::Popup | Qt::FramelessWindowHint)
{
    QSet<QString> seen;
    for (QAction* a : window->findChildren<QAction*>()) {
        if (a->isSeparator() || a->icon().isNull() || a->menu())
            continue;
        QString label = a->text();
        if (const int tab = label.indexOf('\t'); tab >= 0)
            label = label.left(tab);
        label.remove('&');
        if (label.trimmed().isEmpty() || seen.contains(label))
            continue;
        seen.insert(label);
        Entry e{a, label, shortcutOf(a), {}};
        // the English name (action data of the drop-down entries) is searchable too
        e.haystack = fold(label + " " + a->data().toString() + " " + a->toolTip());
        m_entries.push_back(e);
    }
    std::sort(m_entries.begin(), m_entries.end(),
              [](const Entry& x, const Entry& y) { return x.label.localeAwareCompare(y.label) < 0; });

    setStyleSheet("QDialog { background: #23272e; border: 1px solid #4a90d9; border-radius: 6px; }"
                  "QLineEdit { font-size: 15px; padding: 6px; }"
                  "QListWidget { font-size: 13px; border: none; }");
    auto* lay = new QVBoxLayout(this);
    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(tr("Search a command (e.g. fillet, sphere, export)..."));
    m_search->setClearButtonEnabled(true);
    m_search->installEventFilter(this);
    lay->addWidget(m_search);
    m_list = new QListWidget(this);
    m_list->setIconSize(QSize(20, 20));
    lay->addWidget(m_list, 1);
    auto* hint = new QLabel(tr("<small>Enter: run · ↑↓: choose · Esc: close</small>"), this);
    hint->setStyleSheet("color: #8a929c;");
    lay->addWidget(hint);
    connect(m_search, &QLineEdit::textChanged, this, &CommandPalette::refill);
    connect(m_list, &QListWidget::itemActivated, this, &CommandPalette::runCurrent);
    refill();
}

void CommandPalette::refill()
{
    const QStringList words = fold(m_search->text()).split(' ', Qt::SkipEmptyParts);
    m_list->clear();
    for (int i = 0; i < m_entries.size(); ++i) {
        const Entry& e = m_entries[i];
        if (!e.action || !e.action->isEnabled())
            continue;
        if (!std::all_of(words.begin(), words.end(), [&](const QString& w) { return e.haystack.contains(w); }))
            continue;
        auto* item = new QListWidgetItem(e.action->icon(), e.shortcut.isEmpty() ? e.label : e.label + "    " + e.shortcut);
        item->setData(Qt::UserRole, i);
        m_list->addItem(item);
    }
    if (m_list->count())
        m_list->setCurrentRow(0);
}

void CommandPalette::runCurrent()
{
    QListWidgetItem* item = m_list->currentItem();
    if (!item)
        return;
    QPointer<QAction> a = m_entries[item->data(Qt::UserRole).toInt()].action;
    close();
    // after the popup has closed (the command may open its own panel / dialog)
    QTimer::singleShot(0, a, [a] {
        if (a)
            a->trigger();
    });
}

bool CommandPalette::eventFilter(QObject* o, QEvent* e)
{
    if (o == m_search && e->type() == QEvent::KeyPress) {
        auto* k = static_cast<QKeyEvent*>(e);
        const int row = m_list->currentRow();
        switch (k->key()) {
            case Qt::Key_Down: m_list->setCurrentRow(std::min(row + 1, m_list->count() - 1)); return true;
            case Qt::Key_Up: m_list->setCurrentRow(std::max(row - 1, 0)); return true;
            case Qt::Key_Return:
            case Qt::Key_Enter: runCurrent(); return true;
            case Qt::Key_Escape: close(); return true;
            default: break;
        }
    }
    return QDialog::eventFilter(o, e);
}

}  // namespace silex::ui
