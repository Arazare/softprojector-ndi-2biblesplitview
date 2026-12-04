#include "../headers/biblekeymap.hpp"

#include <QSet>
#include <QSqlQuery>

QString BibleKeyMap::resolve(const QString &key) const
{
    return m_map.value(key.trimmed().toLower());
}

void BibleKeyMap::setMap(const QHash<QString, QString> &map)
{
    m_map.clear();
    for (auto it = map.constBegin(); it != map.constEnd(); ++it)
        m_map.insert(it.key().trimmed().toLower(), it.value());
}

QString BibleKeyMap::toText(const QHash<QString, QString> &map)
{
    QStringList parts;
    for (auto it = map.constBegin(); it != map.constEnd(); ++it)
        parts << it.key() + ":" + it.value();
    parts.sort();
    return parts.join("|");
}

QHash<QString, QString> BibleKeyMap::fromText(const QString &text)
{
    QHash<QString, QString> result;
    const QStringList entries = text.split('|', Qt::SkipEmptyParts);
    for (const QString &entry : entries) {
        const int colon = entry.indexOf(':');
        if (colon <= 0)
            continue;
        const QString key = entry.left(colon).trimmed().toLower();
        if (!key.isEmpty())
            result.insert(key, entry.mid(colon + 1).trimmed());
    }
    return result;
}

QStringList BibleKeyMap::knownRhemaKeys()
{
    // Rhema's 10 bundled translations plus SYNO (Russian Synodal, a BibleGateway download)
    return {"KJV", "NIV", "ESV", "NASB", "NKJV", "NLT", "AMP",
            "SpaRV", "FreJND", "PorBLivre", "SYNO"};
}

QString BibleKeyMap::defaultText()
{
    QHash<QString, QString> map;
    for (const QString &k : knownRhemaKeys())
        map.insert(k.toLower(), QString());
    return toText(map);
}

QHash<QString, QString> BibleKeyMap::withGuesses(const QHash<QString, QString> &map)
{
    // Codes other software uses for the same translation (Russian Synodal)
    static const QStringList synodal = {"RST", "RUSV", "SYNO", "SYNOD"};

    struct Installed { QString id, abbr; };
    QList<Installed> bibles;
    QSet<QString> installedIds;
    QSqlQuery sq;
    if (sq.exec("SELECT id, abbreviation FROM BibleVersions ORDER BY id")) {
        while (sq.next()) {
            bibles.append({sq.value(0).toString(), sq.value(1).toString().trimmed()});
            installedIds.insert(sq.value(0).toString());
        }
    }

    QHash<QString, QString> result;
    QSet<QString> referenced;
    for (auto it = map.constBegin(); it != map.constEnd(); ++it) {
        const QString id = installedIds.contains(it.value()) ? it.value() : QString();
        result.insert(it.key(), id);
        if (!id.isEmpty())
            referenced.insert(id);
    }

    for (const Installed &b : bibles) {
        if (referenced.contains(b.id) || b.abbr.isEmpty())
            continue;
        QStringList guesses = {b.abbr.toLower()};
        if (synodal.contains(b.abbr, Qt::CaseInsensitive))
            for (const QString &s : synodal)
                guesses << s.toLower();
        for (const QString &g : guesses) {
            if (!result.contains(g))   // a key points to one Bible only; first claim wins
                result.insert(g, b.id);
        }
    }

    // Every translation key Rhema is known to send, so each one is listed and can be assigned
    for (const QString &k : knownRhemaKeys()) {
        const QString key = k.toLower();
        if (!result.contains(key))
            result.insert(key, QString());   // none until the user picks an installed Bible
    }
    return result;
}
