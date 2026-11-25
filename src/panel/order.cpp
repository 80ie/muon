#include "panel/order.h"

QStringList placed(QStringList order, const QString& id, const QString& before)
{
    if (id == before)
        return order;
    order.removeAll(id);
    const qsizetype at = order.indexOf(before);
    order.insert(at < 0 ? order.size() : at, id);
    return order;
}
