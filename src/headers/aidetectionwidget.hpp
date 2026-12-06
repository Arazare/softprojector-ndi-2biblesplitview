#ifndef AIDETECTIONWIDGET_HPP
#define AIDETECTIONWIDGET_HPP

#include <QWidget>
#include <QElapsedTimer>
#include "rhemareceiver.hpp"

class QListWidget;
class QListWidgetItem;

// "AI Detection" pane: two stacked lists (newest on top) of Bible references received from
// an external detector. Top: direct detections and manual sends. Bottom: semantic guesses
// (last MaxSemanticItems only). Single click = open, double click = open and show (not for
// keys mapped to "none").
class AIDetectionWidget : public QWidget
{
    Q_OBJECT
public:
    explicit AIDetectionWidget(QWidget *parent = nullptr);

public slots:
    void addReference(const RhemaReference &ref);
    void clearAll();
    // Book names in the list: "en" or "ru" (follows the Bible tab's En/Ru button)
    void setBookNamingLang(const QString &lang);

signals:
    // show == true when the entry was double clicked
    void referenceActivated(const RhemaReference &ref, bool show);

private slots:
    void onItemClicked(QListWidgetItem *item);
    void onItemDoubleClicked(QListWidgetItem *item);

private:
    QString bookNameFor(const RhemaReference &ref) const;
    QString locationFor(const RhemaReference &ref) const;
    QString m_bookNamingLang = "en";
    void removeItem(QListWidgetItem *item);
    QListWidget *createList();
    QListWidget *m_directList;
    QListWidget *m_semanticList;
    QElapsedTimer m_doubleClickTimer;
    static const int MaxDirectItems = 200;
    static const int MaxSemanticItems = 10;
};

#endif // AIDETECTIONWIDGET_HPP
