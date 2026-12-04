#ifndef BIBLEKEYMAP_HPP
#define BIBLEKEYMAP_HPP

#include <QHash>
#include <QString>
#include <QStringList>

// Maps the translation key sent by an external app (e.g. Rhema's "SYNO") to an installed
// SoftProjector Bible (BibleVersions.id). Matching is case-insensitive.
// Resolution order: installed abbreviation == key, then each alias of the key, then Bible name.
// The alias table is meant to be edited from a future settings tab (see setAliases / aliases).
class BibleKeyMap
{
public:
    BibleKeyMap();

    // Returns the BibleVersions.id for the key, or an empty string if nothing matches.
    QString resolve(const QString &key) const;

    // key (any case) -> alternative installed abbreviations to try, in order
    QHash<QString, QStringList> aliases() const { return m_aliases; }
    void setAliases(const QHash<QString, QStringList> &aliases);
    void setAlias(const QString &key, const QStringList &abbreviations);

private:
    QHash<QString, QStringList> m_aliases;   // keys stored lower case
    static QString findByAbbreviation(const QString &abbr);
};

#endif // BIBLEKEYMAP_HPP
