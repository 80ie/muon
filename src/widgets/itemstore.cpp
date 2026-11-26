#include "widgets/itemstore.h"

using namespace Qt::StringLiterals;

namespace {

// The form the config file round-trips: a list of text, a flag, a number or text.
QVariant stored(const QVariant& value)
{
    switch (value.metaType().id()) {
    case QMetaType::QStringList:
    case QMetaType::QVariantList:
        return value.toStringList();
    case QMetaType::Bool:
        return value;
    case QMetaType::Int:
    case QMetaType::UInt:
    case QMetaType::Long:
    case QMetaType::ULong:
    case QMetaType::LongLong:
    case QMetaType::ULongLong:
    case QMetaType::Short:
    case QMetaType::UShort:
    case QMetaType::SChar:
    case QMetaType::UChar:
        return value.toLongLong();
    case QMetaType::Double:
    case QMetaType::Float:
        return value.toDouble();
    default:
        return value.toString();
    }
}

} // namespace

ItemStore::ItemStore(QString group, QVariantMap values, QObject* parent)
    : QObject(parent)
    , m_group(std::move(group))
    , m_values(std::move(values))
{
}

QVariant ItemStore::value(const QString& key, const QVariant& fallback) const
{
    return m_values.value(key, fallback);
}

std::optional<int> ItemStore::integer(const QString& key, int least, int most) const
{
    const auto found = m_values.constFind(key);
    if (found == m_values.cend())
        return std::nullopt;
    bool ok = false;
    const int number = found->toString().toInt(&ok);
    if (ok && number >= least && number <= most)
        return number;
    qWarning("%s/%s: bad value", qUtf8Printable(m_group), qUtf8Printable(key));
    return std::nullopt;
}

std::optional<bool> ItemStore::flag(const QString& key) const
{
    const auto found = m_values.constFind(key);
    if (found == m_values.cend())
        return std::nullopt;
    const QString text = found->toString();
    if (text == "true"_L1 || text == "false"_L1)
        return text == "true"_L1;
    qWarning("%s/%s: bad value", qUtf8Printable(m_group), qUtf8Printable(key));
    return std::nullopt;
}

void ItemStore::set(const QVariantMap& values)
{
    bool differs = false;
    for (const auto& [key, value] : values.asKeyValueRange()) {
        if (!value.isValid()) {
            differs |= m_values.remove(key) > 0;
            continue;
        }
        const QVariant kept = stored(value);
        const auto found = m_values.constFind(key);
        if (found != m_values.cend() && found->metaType() == kept.metaType() && *found == kept)
            continue;
        m_values.insert(key, kept);
        differs = true;
    }
    if (differs)
        emit changed();
}

void ItemStore::remove(const QStringList& keys)
{
    bool removed = false;
    for (const QString& key : keys)
        removed |= m_values.remove(key) > 0;
    if (removed)
        emit changed();
}
