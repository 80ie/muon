#include "widgets/itemstore.h"

using namespace Qt::StringLiterals;

namespace {

// The form QSettings reads back: text, or a list of two or more.
QVariant stored(const QVariant& value)
{
    if (value.metaType() != QMetaType::fromType<QStringList>())
        return value.toString();
    const QStringList list = value.toStringList();
    return list.size() < 2 ? QVariant(list.value(0)) : QVariant(list);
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
        const QVariant text = stored(value);
        const auto found = m_values.constFind(key);
        if (found != m_values.cend() && *found == text)
            continue;
        m_values.insert(key, text);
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
