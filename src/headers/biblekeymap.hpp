#ifndef BIBLEKEYMAP_HPP
#define BIBLEKEYMAP_HPP

#include <QHash>
#include <QString>
#include <QStringList>

// Maps the translation key sent by an external app (e.g. Rhema's "SYNO") to exactly one
// installed SoftProjector Bible (BibleVersions.id). Matching is case-insensitive.
// A key with no entry, or whose Bible is "none", resolves to an empty id (no guessing at
// lookup time). The table is edited in Settings > AI Detection and saved in
// GeneralSettings::bibleAliases; guesses for newly installed Bibles are made by withGuesses().
class BibleKeyMap
{
public:
    // Returns the BibleVersions.id for the key, or an empty string for "none"/unknown.
    QString resolve(const QString &key) const;

    // key (lower case) -> BibleVersions.id (empty = none)
    void setMap(const QHash<QString, QString> &map);
    QHash<QString, QString> map() const { return m_map; }

    // Text form used for saving: "key:id|key2:id2" (id empty = none; no '=' or newlines)
    static QString toText(const QHash<QString, QString> &map);
    static QHash<QString, QString> fromText(const QString &text);

    // Translation keys Rhema is known to send (shipped in the default table, all "none")
    static QStringList knownRhemaKeys();
    static QString defaultText();

    // Drops mappings to Bibles that are no longer installed (-> none) and adds guessed keys
    // for installed Bibles that no key points to yet. Never overrides existing keys.
    static QHash<QString, QString> withGuesses(const QHash<QString, QString> &map);

private:
    QHash<QString, QString> m_map;
};

#endif // BIBLEKEYMAP_HPP
