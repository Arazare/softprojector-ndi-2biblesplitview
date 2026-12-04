#include "../headers/biblekeymap.hpp"

#include <QSqlQuery>

BibleKeyMap::BibleKeyMap()
{
    // Defaults; the Russian Synodal translation goes by several codes in other software
    m_aliases.insert("syno", {"RST", "RUSV", "SYNOD"});
    m_aliases.insert("rusv", {"RST", "SYNO", "SYNOD"});
    m_aliases.insert("rst", {"RUSV", "SYNO", "SYNOD"});
    m_aliases.insert("synod", {"RST", "RUSV", "SYNO"});
}

void BibleKeyMap::setAliases(const QHash<QString, QStringList> &aliases)
{
    m_aliases.clear();
    for (auto it = aliases.constBegin(); it != aliases.constEnd(); ++it)
        m_aliases.insert(it.key().trimmed().toLower(), it.value());
}

void BibleKeyMap::setAlias(const QString &key, const QStringList &abbreviations)
{
    m_aliases.insert(key.trimmed().toLower(), abbreviations);
}

QString BibleKeyMap::findByAbbreviation(const QString &abbr)
{
    QSqlQuery sq;
    sq.prepare("SELECT id FROM BibleVersions WHERE lower(trim(abbreviation)) = ? ORDER BY id LIMIT 1");
    sq.addBindValue(abbr.trimmed().toLower());
    if (sq.exec() && sq.next())
        return sq.value(0).toString();
    return QString();
}

QString BibleKeyMap::resolve(const QString &key) const
{
    const QString k = key.trimmed();
    if (k.isEmpty())
        return QString();

    QString id = findByAbbreviation(k);
    if (!id.isEmpty())
        return id;

    for (const QString &alt : m_aliases.value(k.toLower())) {
        id = findByAbbreviation(alt);
        if (!id.isEmpty())
            return id;
    }

    QSqlQuery sq;
    sq.prepare("SELECT id FROM BibleVersions WHERE lower(trim(bible_name)) = ? ORDER BY id LIMIT 1");
    sq.addBindValue(k.toLower());
    if (sq.exec() && sq.next())
        return sq.value(0).toString();
    return QString();
}
