#ifndef FONTUTIL_HPP
#define FONTUTIL_HPP

#include <QFont>
#include <QString>

// Loads a font from a stored description; leaves the font unchanged when the
// description is empty (avoids "QFont::fromString: Invalid description '(empty)'").
inline void loadFontString(QFont &font, const QString &desc)
{
    const QString d = desc.trimmed();
    // Also reject descriptions with an empty family, e.g. ",28,-1,5,50,0,0,0,0,0"
    if(!d.isEmpty() && !d.startsWith(','))
        font.fromString(d);
}

#endif // FONTUTIL_HPP
