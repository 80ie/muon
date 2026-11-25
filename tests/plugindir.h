#pragma once

#include <QCoreApplication>
#include <QString>

// Where the build tree keeps the built-ins, which the tests load rather than anything installed.
inline QString buildPluginDirectory()
{
    return QCoreApplication::applicationDirPath() + QStringLiteral("/../lib/jian/plugins");
}
