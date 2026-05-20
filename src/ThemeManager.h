#pragma once

#include "NoteTypes.h"

#include <QCoreApplication>

class ThemeManager
{
public:
    static QVector<ThemeDefinition> getThemes()
    {
        return {
            {
                QStringLiteral("warm"),
                QCoreApplication::translate("ThemeManager", "暖白"),
                QStringLiteral("#F6F1E6"),
                QStringLiteral("#383838"),
                QStringLiteral("#8A857C"),
                QStringLiteral("#E4D7C4"),
                QStringLiteral("#D2AE4C")
            },
            {
                QStringLiteral("yellow"),
                QCoreApplication::translate("ThemeManager", "浅黄"),
                QStringLiteral("#F7EDB5"),
                QStringLiteral("#4A4332"),
                QStringLiteral("#93886A"),
                QStringLiteral("#E8DB97"),
                QStringLiteral("#D4AD47")
            },
            {
                QStringLiteral("pink"),
                QCoreApplication::translate("ThemeManager", "粉色"),
                QStringLiteral("#F2D5DE"),
                QStringLiteral("#4E4145"),
                QStringLiteral("#9A8088"),
                QStringLiteral("#E6C1CB"),
                QStringLiteral("#D18D9F")
            },
            {
                QStringLiteral("dark"),
                QCoreApplication::translate("ThemeManager", "深灰"),
                QStringLiteral("#3E4146"),
                QStringLiteral("#F4F1EB"),
                QStringLiteral("#BBB7B1"),
                QStringLiteral("#51545B"),
                QStringLiteral("#D2AE4C")
            }
        };
    }

    static ThemeDefinition getTheme(const QString& strThemeId)
    {
        const QVector<ThemeDefinition> vecThemes = getThemes();
        for (const ThemeDefinition& stTheme : vecThemes)
        {
            if (stTheme.strId == strThemeId)
            {
                return stTheme;
            }
        }

        return vecThemes.first();
    }
};
