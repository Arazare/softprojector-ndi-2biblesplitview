#include "../headers/rhemareceiver.hpp"

#include <QLocalSocket>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>
#include <QPointer>
#include <QDebug>

RhemaReceiver::RhemaReceiver(QObject *parent)
    : QObject(parent), m_server(new QLocalServer(this))
{
    m_server->setSocketOptions(QLocalServer::WorldAccessOption);
    connect(m_server, &QLocalServer::newConnection, this, &RhemaReceiver::onNewConnection);
}

void RhemaReceiver::stop()
{
    m_server->close();
}

bool RhemaReceiver::start(const QString &name)
{
    if (m_server->isListening())
        return true;
    QString serverName = name;
#ifdef Q_OS_MACOS
    // On macOS a bare name maps to a socket under the per-user $TMPDIR, which other
    // apps cannot predict. Use a fixed, documented path instead: /tmp/<name>.sock
    if (!serverName.contains('/'))
        serverName = QStringLiteral("/tmp/") + serverName + QStringLiteral(".sock");
#endif
    QLocalServer::removeServer(serverName);   // clear a stale socket
    if (!m_server->listen(serverName)) {
        qWarning() << "Rhema receiver: cannot listen on" << serverName << m_server->errorString();
        return false;
    }
    return true;
}

void RhemaReceiver::onNewConnection()
{
    while (QLocalSocket *socket = m_server->nextPendingConnection()) {
        connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
        // Rhema writes its line right after connecting; it may already be buffered, and it
        // sends exactly one line, so answer once and ignore anything after that.
        QPointer<QLocalSocket> sock(socket);
        auto process = [this, sock]() {
            if (!sock || sock->property("handled").toBool() || !sock->canReadLine())
                return;
            sock->setProperty("handled", true);
            handleLine(sock, sock->readLine());
        };
        connect(socket, &QLocalSocket::readyRead, this, process);
        if (socket->bytesAvailable() > 0)
            QMetaObject::invokeMethod(this, process, Qt::QueuedConnection);
        // Drop connections that never send a full line
        QPointer<QLocalSocket> guard(socket);
        QTimer::singleShot(5000, socket, [guard]() {
            if (guard && guard->state() != QLocalSocket::UnconnectedState)
                guard->disconnectFromServer();
        });
    }
}

void RhemaReceiver::reply(QLocalSocket *socket, const QString &requestId, bool ok, const QString &error)
{
    QJsonObject res{{"protocol", 1}, {"request_id", requestId}, {"ok", ok}};
    if (!ok)
        res["error"] = error;
    socket->write(QJsonDocument(res).toJson(QJsonDocument::Compact) + "\n");
    socket->flush();
    socket->disconnectFromServer();
}

void RhemaReceiver::handleLine(QLocalSocket *socket, const QByteArray &line)
{
    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(line, &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject()) {
        reply(socket, QString(), false, "parse_error");
        return;
    }
    const QJsonObject o = doc.object();
    const QString requestId = o.value("request_id").toString();

    if (o.value("protocol").toInt() != 1) {
        reply(socket, requestId, false, "unsupported_protocol");
        return;
    }
    if (o.value("action").toString() != "show_bible_reference") {
        reply(socket, requestId, false, "unknown_action");
        return;
    }

    RhemaReference ref;
    ref.bookNumber = o.value("book_number").toInt();
    if (ref.bookNumber < 1 || ref.bookNumber > 66) {
        reply(socket, requestId, false, "unknown_book");
        return;
    }
    ref.chapter = o.value("chapter").toInt();
    if (ref.chapter < 1) {
        reply(socket, requestId, false, "verse_out_of_range");
        return;
    }
    ref.verseStart = qMax(0, o.value("verse_start").toInt());
    ref.verseEnd = qMax(ref.verseStart, o.value("verse_end").toInt());
    ref.translationKey = o.value("translation").toString();
    ref.language = o.value("language").toString();
    ref.versification = o.value("versification").toString();
    ref.bookName = o.value("book").toString();
    ref.text = o.value("text").toString();
    ref.requestId = requestId;
    // Optional, only on automatic sends: how the verse was found and how sure Rhema is
    ref.detection = o.value("detection").toString();
    if (o.contains("confidence"))
        ref.confidence = qBound(0, qRound(o.value("confidence").toDouble()), 100);
    // Not installed is not a failure: the verse is still listed and opens in the current Bible
    ref.bibleId = m_keyMap.resolve(ref.translationKey);

    emit referenceReceived(ref);
    reply(socket, requestId, true);
}
