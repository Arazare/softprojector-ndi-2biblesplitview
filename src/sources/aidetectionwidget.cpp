#include "../headers/aidetectionwidget.hpp"

#include <QListWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QMouseEvent>
#include <QSqlQuery>

namespace {
const int RefRole = Qt::UserRole + 1;
}

// Row widget for one received verse: [abbr ...... Yes? X] over the centered location.
class AIVerseItemWidget : public QWidget
{
    Q_OBJECT
public:
    AIVerseItemWidget(const QString &abbr, const QString &location, bool installed, QWidget *parent = nullptr)
        : QWidget(parent)
    {
        auto *top = new QHBoxLayout;
        top->setContentsMargins(0, 0, 0, 0);
        auto *abbrLabel = new QLabel(abbr);
        abbrLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
        QFont f = abbrLabel->font();
        f.setBold(true);
        abbrLabel->setFont(f);
        if (!installed)   // key maps to "none" in Settings > AI Detection
            abbrLabel->setStyleSheet("QLabel { background-color: #c62828; color: white; "
                                     "border-radius: 3px; padding: 0px 4px; }");

        m_yes = new QPushButton(tr("Yes?"));
        m_yes->setCursor(Qt::PointingHandCursor);
        m_yes->setFocusPolicy(Qt::NoFocus);
        m_yes->setStyleSheet("QPushButton { background-color: #d0d0d0; color: #202020; border: 1px solid #808080; "
                             "border-radius: 3px; padding: 0px 6px; }"
                             "QPushButton:hover { background-color: #c0c0c0; }");
        m_yes->setFixedHeight(20);
        m_yes->hide();

        m_clear = new QPushButton(QStringLiteral("✖"));
        m_clear->setFlat(true);
        m_clear->setCursor(Qt::PointingHandCursor);
        m_clear->setFocusPolicy(Qt::NoFocus);
        m_clear->setToolTip(tr("Clear"));
        m_clear->setFixedSize(20, 20);
        m_clear->setStyleSheet("QPushButton { color: #b2b2b2; }");   // 70% of white

        top->addWidget(abbrLabel);
        top->addStretch();
        top->addWidget(m_yes);
        top->addWidget(m_clear);

        auto *loc = new QLabel(location);
        loc->setAttribute(Qt::WA_TransparentForMouseEvents);
        loc->setAlignment(Qt::AlignCenter);
        loc->setWordWrap(true);
        QFont lf = loc->font();
        lf.setPointSizeF(lf.pointSizeF() * 1.2);
        loc->setFont(lf);

        auto *lay = new QVBoxLayout(this);
        lay->setContentsMargins(6, 1, 2, 2);
        lay->setSpacing(0);
        lay->addLayout(top);
        lay->addWidget(loc);

        m_timer.setSingleShot(true);
        m_timer.setInterval(5000);
        connect(&m_timer, &QTimer::timeout, m_yes, &QWidget::hide);
        connect(m_clear, &QPushButton::clicked, this, [this]() {
            m_yes->show();
            m_timer.start();   // restarts the 5 s window on repeated clicks
        });
        connect(m_yes, &QPushButton::clicked, this, &AIVerseItemWidget::confirmed);
    }

signals:
    void confirmed();
    void doubleClicked();

protected:
    // The row widget sits on top of the list item, so handle the double click here
    // instead of relying on it propagating to the list.
    void mouseDoubleClickEvent(QMouseEvent *event) override
    {
        event->accept();
        emit doubleClicked();
    }

private:
    QPushButton *m_yes;
    QPushButton *m_clear;
    QTimer m_timer;
};

AIDetectionWidget::AIDetectionWidget(QWidget *parent)
    : QWidget(parent), m_list(new QListWidget(this))
{
    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->addWidget(m_list);
    m_list->setSpacing(1);
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    connect(m_list, &QListWidget::itemClicked, this, &AIDetectionWidget::onItemClicked);
    connect(m_list, &QListWidget::itemDoubleClicked, this, &AIDetectionWidget::onItemDoubleClicked);
}

QString AIDetectionWidget::bookNameFor(const RhemaReference &ref) const
{
    // Name in the resolved Bible's language; fall back to the English label from the sender
    if (!ref.bibleId.isEmpty()) {
        QSqlQuery sq;
        sq.prepare("SELECT book_name FROM BibleBooks WHERE bible_id = ? AND id = ?");
        sq.addBindValue(ref.bibleId);
        sq.addBindValue(ref.bookNumber);
        if (sq.exec() && sq.next() && !sq.value(0).toString().trimmed().isEmpty())
            return sq.value(0).toString().trimmed();
    }
    return ref.bookName;
}

void AIDetectionWidget::addReference(const RhemaReference &ref)
{
    QString location = QString("%1 %2").arg(bookNameFor(ref)).arg(ref.chapter);
    if (ref.verseStart > 0) {
        location += QString(":%1").arg(ref.verseStart);
        if (ref.verseEnd > ref.verseStart)
            location += QString("-%1").arg(ref.verseEnd);
    }

    auto *item = new QListWidgetItem;
    item->setData(RefRole, QVariant::fromValue(QVariantMap{
        {"translation", ref.translationKey}, {"language", ref.language},
        {"versification", ref.versification}, {"book", ref.bookName},
        {"bookNumber", ref.bookNumber}, {"chapter", ref.chapter},
        {"verseStart", ref.verseStart}, {"verseEnd", ref.verseEnd},
        {"text", ref.text}, {"requestId", ref.requestId}, {"bibleId", ref.bibleId}}));

    auto *w = new AIVerseItemWidget(ref.translationKey, location, !ref.bibleId.isEmpty());
    item->setSizeHint(w->sizeHint());
    m_list->insertItem(0, item);   // newest on top
    m_list->setItemWidget(item, w);
    connect(w, &AIVerseItemWidget::confirmed, this, [this, item]() { removeItem(item); });
    connect(w, &AIVerseItemWidget::doubleClicked, this, [this, item]() { onItemDoubleClicked(item); });

    while (m_list->count() > MaxItems)
        delete m_list->takeItem(m_list->count() - 1);
    m_list->scrollToTop();
}

void AIDetectionWidget::clearAll()
{
    m_list->clear();
}

void AIDetectionWidget::removeItem(QListWidgetItem *item)
{
    // Called from a signal of the item's own widget: delete after control returns to the event loop
    QMetaObject::invokeMethod(this, [this, item]() {
        const int row = m_list->row(item);
        if (row >= 0)
            delete m_list->takeItem(row);
    }, Qt::QueuedConnection);
}

static RhemaReference referenceFromItem(QListWidgetItem *item)
{
    const QVariantMap m = item->data(RefRole).toMap();
    RhemaReference r;
    r.translationKey = m["translation"].toString();
    r.language = m["language"].toString();
    r.versification = m["versification"].toString();
    r.bookName = m["book"].toString();
    r.bookNumber = m["bookNumber"].toInt();
    r.chapter = m["chapter"].toInt();
    r.verseStart = m["verseStart"].toInt();
    r.verseEnd = m["verseEnd"].toInt();
    r.text = m["text"].toString();
    r.requestId = m["requestId"].toString();
    r.bibleId = m["bibleId"].toString();
    return r;
}

void AIDetectionWidget::onItemClicked(QListWidgetItem *item)
{
    // Qt also emits clicked on the release that ends a double click; ignore it so the
    // "open only" request does not follow the "open and show" one.
    if (m_doubleClickTimer.isValid() && m_doubleClickTimer.elapsed() < 500)
        return;
    if (item)
        emit referenceActivated(referenceFromItem(item), false);
}

void AIDetectionWidget::onItemDoubleClicked(QListWidgetItem *item)
{
    if (!item)
        return;
    m_doubleClickTimer.start();
    const RhemaReference r = referenceFromItem(item);
    if (r.bibleId.isEmpty())
        return;   // key maps to "none": never put it on the projector
    emit referenceActivated(r, true);
}

#include "aidetectionwidget.moc"
