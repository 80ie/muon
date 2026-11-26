#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>

#include <limits>
#include <optional>

// One item's settings, keys to the forms the config file keeps: text, a number, a flag or a list
// of text. The item reads them when it is made and writes them as the user changes them; the
// program saves them.
class ItemStore : public QObject {
    Q_OBJECT

public:
    ItemStore(QString group, QVariantMap values, QObject* parent = nullptr);

    // The item's key, which names it in warnings.
    const QString& group() const { return m_group; }
    const QVariantMap& values() const { return m_values; }
    QVariant value(const QString& key, const QVariant& fallback = QVariant()) const;
    // The number `key` holds from `least` to `most`. None where it holds nothing, or, with a
    // warning, something else.
    std::optional<int> integer(
        const QString& key, int least, int most = std::numeric_limits<int>::max()) const;
    // Likewise `true` or `false`.
    std::optional<bool> flag(const QString& key) const;

    // A value that is not valid removes its key.
    void set(const QVariantMap& values);
    void remove(const QStringList& keys);

signals:
    // set() or remove() changed what the store holds.
    void changed();

private:
    QString m_group;
    QVariantMap m_values;
};
