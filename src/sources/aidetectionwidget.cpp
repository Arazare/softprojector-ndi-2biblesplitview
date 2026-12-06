#include "../headers/aidetectionwidget.hpp"

#include <QListWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QMouseEvent>
#include <QSplitter>
#include "../headers/bible.hpp"

namespace {
const int RefRole = Qt::UserRole + 1;
}

// Row widget for one received verse: [abbr ...... Yes? X] over the centered location.
class AIVerseItemWidget : public QWidget
{
    Q_OBJECT
public:
    AIVerseItemWidget(const QString &abbr, const QString &location, bool installed,
                      int confidence = -1, QWidget *parent = nullptr)
        : QWidget(parent)
    {
        auto *top = new QHBoxLayout;
        top->setContentsMargins(0, 0, 0, 0);
        auto *abbrLabel = new QLabel(abbr);
        abbrLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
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
        if (confidence >= 0) {   // semantic guess: show how sure Rhema is
            auto *conf = new QLabel(QString("%1%").arg(confidence));
            conf->setAttribute(Qt::WA_TransparentForMouseEvents);
            conf->setToolTip(tr("Confidence"));
            conf->setStyleSheet("QLabel { color: #e6e6e6; font-weight: bold; padding-left: 6px; }");   // 90% of white
            top->addWidget(conf);
        }
        top->addStretch();
        top->addWidget(m_yes);
        top->addWidget(m_clear);

        m_loc = new QLabel(location);
        m_loc->setAttribute(Qt::WA_TransparentForMouseEvents);
        m_loc->setAlignment(Qt::AlignCenter);
        m_loc->setWordWrap(true);
        QFont lf = m_loc->font();
        lf.setPointSizeF(lf.pointSizeF() * 1.2);
        m_loc->setFont(lf);

        auto *lay = new QVBoxLayout(this);
        lay->setContentsMargins(6, 1, 2, 2);
        lay->setSpacing(0);
        lay->addLayout(top);
        lay->addWidget(m_loc);

        // Thin gray frame around each entry (scoped by object name so child widgets keep their style)
        setObjectName("aiVerseItem");
        setAttribute(Qt::WA_StyledBackground);
        setStyleSheet("#aiVerseItem { border: 1px solid #808080; border-radius: 3px; }");

        m_timer.setSingleShot(true);
        m_timer.setInterval(5000);
        connect(&m_timer, &QTimer::timeout, m_yes, &QWidget::hide);
        connect(m_clear, &QPushButton::clicked, this, [this]() {
            m_yes->show();
            m_timer.start();   // restarts the 5 s window on repeated clicks
        });
        connect(m_yes, &QPushButton::clicked, this, &AIVerseItemWidget::confirmed);
    }

    void setLocation(const QString &location) { m_loc->setText(location); }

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
    QLabel *m_loc;
    QPushButton *m_yes;
    QPushButton *m_clear;
    QTimer m_timer;
};

AIDetectionWidget::AIDetectionWidget(QWidget *parent)
    : QWidget(parent)
{
    m_directList = createList();
    m_semanticList = createList();

    auto makeSection = [](const QString &title, QListWidget *list) {
        auto *section = new QWidget;
        auto *v = new QVBoxLayout(section);
        v->setContentsMargins(0, 0, 0, 0);
        v->setSpacing(2);
        auto *label = new QLabel(title);
        QFont f = label->font();
        f.setBold(true);
        label->setFont(f);
        v->addWidget(label);
        v->addWidget(list);
        return section;
    };

    auto *splitter = new QSplitter(Qt::Vertical, this);
    splitter->setChildrenCollapsible(false);
    splitter->addWidget(makeSection(tr("Direct"), m_directList));
    splitter->addWidget(makeSection(tr("Semantic"), m_semanticList));
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 1);

    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->addWidget(splitter);
}

QListWidget *AIDetectionWidget::createList()
{
    auto *list = new QListWidget;
    list->setSpacing(1);
    list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    connect(list, &QListWidget::itemClicked, this, &AIDetectionWidget::onItemClicked);
    connect(list, &QListWidget::itemDoubleClicked, this, &AIDetectionWidget::onItemDoubleClicked);
    return list;
}

QString AIDetectionWidget::bookNameFor(const RhemaReference &ref) const
{
    // Name in the chosen En/Ru language; fall back to the label from the sender
    const QString name = Bible::standardBookName(ref.bookNumber, m_bookNamingLang);
    return name.isEmpty() ? ref.bookName : name;
}

QString AIDetectionWidget::locationFor(const RhemaReference &ref) const
{
    QString location = QString("%1 %2").arg(bookNameFor(ref)).arg(ref.chapter);
    if (ref.verseStart > 0) {
        location += QString(":%1").arg(ref.verseStart);
        if (ref.verseEnd > ref.verseStart)
            location += QString("-%1").arg(ref.verseEnd);
    }
    return location;
}

void AIDetectionWidget::addReference(const RhemaReference &ref)
{
    const QString location = locationFor(ref);

    auto *item = new QListWidgetItem;
    item->setData(RefRole, QVariant::fromValue(QVariantMap{
        {"translation", ref.translationKey}, {"language", ref.language},
        {"versification", ref.versification}, {"book", ref.bookName},
        {"bookNumber", ref.bookNumber}, {"chapter", ref.chapter},
        {"verseStart", ref.verseStart}, {"verseEnd", ref.verseEnd},
        {"text", ref.text}, {"requestId", ref.requestId}, {"bibleId", ref.bibleId},
        {"detection", ref.detection}, {"confidence", ref.confidence}}));

    // Semantic guesses go to the bottom list; direct detections and manual sends to the top
    const bool semantic = ref.isSemantic();
    QListWidget *list = semantic ? m_semanticList : m_directList;
    const int maxItems = semantic ? MaxSemanticItems : MaxDirectItems;

    auto *w = new AIVerseItemWidget(ref.translationKey, location, !ref.bibleId.isEmpty(),
                                    semantic ? ref.confidence : -1);
    item->setSizeHint(w->sizeHint());
    list->insertItem(0, item);   // newest on top
    list->setItemWidget(item, w);
    connect(w, &AIVerseItemWidget::confirmed, this, [this, item]() { removeItem(item); });
    connect(w, &AIVerseItemWidget::doubleClicked, this, [this, item]() { onItemDoubleClicked(item); });

    while (list->count() > maxItems)   // drop the oldest
        delete list->takeItem(list->count() - 1);
    list->scrollToTop();
}

void AIDetectionWidget::clearAll()
{
    m_directList->clear();
    m_semanticList->clear();
}

static RhemaReference referenceFromItem(QListWidgetItem *item);

void AIDetectionWidget::setBookNamingLang(const QString &lang)
{
    m_bookNamingLang = (lang == "ru") ? QString("ru") : QString("en");
    // Relabel the entries already in the list
    for (QListWidget *list : {m_directList, m_semanticList}) {
        for (int i = 0; i < list->count(); ++i) {
            QListWidgetItem *item = list->item(i);
            if (auto *w = qobject_cast<AIVerseItemWidget *>(list->itemWidget(item)))
                w->setLocation(locationFor(referenceFromItem(item)));
        }
    }
}

void AIDetectionWidget::removeItem(QListWidgetItem *item)
{
    // Called from a signal of the item's own widget: delete after control returns to the event loop.
    // Find the item by pointer only, since it may already have been trimmed or cleared meanwhile.
    QMetaObject::invokeMethod(this, [this, item]() {
        for (QListWidget *list : {m_directList, m_semanticList}) {
            for (int row = 0; row < list->count(); ++row) {
                if (list->item(row) == item) {
                    delete list->takeItem(row);
                    return;
                }
            }
        }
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
    r.detection = m["detection"].toString();
    r.confidence = m.value("confidence", -1).toInt();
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
