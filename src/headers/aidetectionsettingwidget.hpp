#ifndef AIDETECTIONSETTINGWIDGET_HPP
#define AIDETECTIONSETTINGWIDGET_HPP

#include <QWidget>

class QTableWidget;

// Settings page for AI Detection: editable table, one row per Rhema translation key with
// a drop-down choosing the single installed Bible it opens (or "None").
class AIDetectionSettingWidget : public QWidget
{
    Q_OBJECT
public:
    explicit AIDetectionSettingWidget(QWidget *parent = nullptr);

    // Text form from BibleKeyMap::toText / fromText
    void setAliasText(const QString &text);
    QString aliasText() const;

private slots:
    void addRow();
    void removeSelectedRows();
    void resetToDefaults();

private:
    void addRow(const QString &key, const QString &bibleId);

    QTableWidget *m_table;
};

#endif // AIDETECTIONSETTINGWIDGET_HPP
