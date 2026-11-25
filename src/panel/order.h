#pragma once

#include <QStringList>

// `order` with `id` taken from where it is, if it is there, and put back before `before`, or
// last when `before` is empty or not in the order.
QStringList placed(QStringList order, const QString& id, const QString& before);
