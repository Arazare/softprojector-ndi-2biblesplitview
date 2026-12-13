#ifndef AIDETECTIONSETTINGWIDGET_HPP
#define AIDETECTIONSETTINGWIDGET_HPP

#include <QWidget>

class QTableWidget;
class QCheckBox;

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
    void setTransportEnabled(bool enabled);
    bool transportEnabled() const;

private slots:
    void addRow();
    void removeSelectedRows();
    void resetToDefaults();

private:
    void addRow(const QString &key, const QString &bibleId);

    QTableWidget *m_table;
    QCheckBox *m_transportCheck;
};

#endif // AIDETECTIONSETTINGWIDGET_HPP
