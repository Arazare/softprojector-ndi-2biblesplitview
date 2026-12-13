#include "../headers/aidetectionsettingwidget.hpp"
#include "../headers/biblekeymap.hpp"

#include <algorithm>
#include <functional>
#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSqlQuery>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QWheelEvent>

namespace {
// Combo box that only changes by clicking: the mouse wheel scrolls the table instead
class NoWheelComboBox : public QComboBox
{
public:
    explicit NoWheelComboBox(QWidget *parent = nullptr) : QComboBox(parent)
    {
        setFocusPolicy(Qt::ClickFocus);
    }

protected:
    void wheelEvent(QWheelEvent *event) override { event->ignore(); }
};
}

AIDetectionSettingWidget::AIDetectionSettingWidget(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);

    auto *title = new QLabel(tr("AI Detection Settings"));
    QFont f = title->font();
    f.setBold(true);
    title->setFont(f);
    layout->addWidget(title);

    m_transportCheck = new QCheckBox(tr("Enable AI message transport (app layer)"));
    m_transportCheck->setChecked(false);
    m_transportCheck->setToolTip(tr("Listens for AI Detection messages from Rhema (\"Send to App\"). "
                                    "This needs a custom build of the Rhema app, which is not included."));
    layout->addWidget(m_transportCheck);

    auto *help = new QLabel(tr("Each translation key sent by Rhema points to exactly one installed Bible. "
                               "Keys for newly installed Bibles are guessed automatically; check them and pick "
                               "the correct Bible. Keys set to \"None\" (or missing here) still open in the "
                               "current main Bible on single click, but double click does nothing."));
    help->setWordWrap(true);
    layout->addWidget(help);

    m_table = new QTableWidget(0, 2);
    m_table->setHorizontalHeaderLabels({tr("Rhema key"), tr("Installed Bible")});
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    layout->addWidget(m_table, 1);

    auto *buttons = new QHBoxLayout;
    auto *add = new QPushButton(tr("Add"));
    auto *remove = new QPushButton(tr("Remove"));
    auto *reset = new QPushButton(tr("Reset (guess again)"));
    buttons->addWidget(add);
    buttons->addWidget(remove);
    buttons->addStretch();
    buttons->addWidget(reset);
    layout->addLayout(buttons);

    connect(add, &QPushButton::clicked, this, qOverload<>(&AIDetectionSettingWidget::addRow));
    connect(remove, &QPushButton::clicked, this, &AIDetectionSettingWidget::removeSelectedRows);
    connect(reset, &QPushButton::clicked, this, &AIDetectionSettingWidget::resetToDefaults);
}

void AIDetectionSettingWidget::addRow(const QString &key, const QString &bibleId)
{
    const int row = m_table->rowCount();
    m_table->insertRow(row);
    m_table->setItem(row, 0, new QTableWidgetItem(key));

    auto *combo = new NoWheelComboBox;
    combo->addItem(tr("None"), QString());
    QSqlQuery sq;
    if (sq.exec("SELECT id, abbreviation, bible_name FROM BibleVersions ORDER BY bible_name")) {
        while (sq.next())
            combo->addItem(QString("%1 (%2)").arg(sq.value(2).toString().trimmed(),
                                                  sq.value(1).toString().trimmed()),
                           sq.value(0).toString());
    }
    const int idx = combo->findData(bibleId);
    combo->setCurrentIndex(idx >= 0 ? idx : 0);
    m_table->setCellWidget(row, 1, combo);
}

void AIDetectionSettingWidget::addRow()
{
    addRow(QString(), QString());
    const int row = m_table->rowCount() - 1;
    m_table->setCurrentCell(row, 0);
    m_table->editItem(m_table->item(row, 0));
}

void AIDetectionSettingWidget::removeSelectedRows()
{
    QList<int> rows;
    const auto ranges = m_table->selectedRanges();
    for (const auto &r : ranges)
        for (int i = r.topRow(); i <= r.bottomRow(); ++i)
            rows << i;
    std::sort(rows.begin(), rows.end(), std::greater<int>());
    rows.erase(std::unique(rows.begin(), rows.end()), rows.end());
    for (int row : rows)
        m_table->removeRow(row);
}

void AIDetectionSettingWidget::resetToDefaults()
{
    setAliasText(QString());
}

void AIDetectionSettingWidget::setAliasText(const QString &text)
{
    m_table->setRowCount(0);
    // Adds guessed keys for installed Bibles nothing points to; unknown Bibles become "none"
    const QHash<QString, QString> map = BibleKeyMap::withGuesses(BibleKeyMap::fromText(text));
    QStringList keys = map.keys();
    keys.sort();
    for (const QString &k : keys)
        addRow(k, map.value(k));
}

QString AIDetectionSettingWidget::aliasText() const
{
    QHash<QString, QString> map;
    for (int row = 0; row < m_table->rowCount(); ++row) {
        const QTableWidgetItem *k = m_table->item(row, 0);
        const auto *combo = qobject_cast<QComboBox *>(m_table->cellWidget(row, 1));
        // ':' and '|' are the storage separators
        const QString key = (k ? k->text() : QString()).remove('|').remove(':').trimmed().toLower();
        if (key.isEmpty())
            continue;
        map.insert(key, combo ? combo->currentData().toString() : QString());
    }
    return BibleKeyMap::toText(map);
}

void AIDetectionSettingWidget::setTransportEnabled(bool enabled)
{
    m_transportCheck->setChecked(enabled);
}

bool AIDetectionSettingWidget::transportEnabled() const
{
    return m_transportCheck->isChecked();
}
