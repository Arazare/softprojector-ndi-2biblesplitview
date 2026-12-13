#ifndef RHEMARECEIVER_HPP
#define RHEMARECEIVER_HPP

#include <QObject>
#include <QString>
#include <QLocalServer>
#include "biblekeymap.hpp"

// One Bible reference received through the Rhema "Send to App" protocol v1.
struct RhemaReference
{
    QString translationKey;   // key as sent, e.g. "SYNO"
    QString language;
    QString versification;    // "english" or "synodal"
    QString bookName;         // English label sent by the sender
    int bookNumber = 0;       // canonical 1..66
    int chapter = 0;
    int verseStart = 0;       // 0 = whole chapter
    int verseEnd = 0;
    QString text;
    QString requestId;
    QString bibleId;          // resolved BibleVersions.id, empty when not installed
    QString detection;        // "direct", "semantic", or empty (manual send)
    int confidence = -1;      // 0..100 on automatic sends, -1 when not given
    bool isSemantic() const { return detection == QLatin1String("semantic"); }
};

// Listens on a local socket (Windows named pipe / Unix socket) for one JSON line per
// connection and answers with one JSON line.
class RhemaReceiver : public QObject
{
    Q_OBJECT
public:
    explicit RhemaReceiver(QObject *parent = nullptr);
    // Windows/Linux: local socket name "softprojector2" (named pipe on Windows).
    // macOS: fixed Unix socket path /tmp/softprojector2.sock
    bool start(const QString &name = QStringLiteral("softprojector2"));
    void stop();
    bool isListening() const { return m_server->isListening(); }
    BibleKeyMap &keyMap() { return m_keyMap; }

signals:
    void referenceReceived(const RhemaReference &ref);

private slots:
    void onNewConnection();

private:
    void handleLine(class QLocalSocket *socket, const QByteArray &line);
    void reply(class QLocalSocket *socket, const QString &requestId, bool ok, const QString &error = QString());

    QLocalServer *m_server;
    BibleKeyMap m_keyMap;
};

#endif // RHEMARECEIVER_HPP
