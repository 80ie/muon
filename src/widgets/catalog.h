#pragma once

#include <QStringList>

class Services;
class ShelfWidget;
struct ItemContext;

// The item types that can run here, in the panel's default order. World View needs fvwm and the
// tray stalonetray, when there is X to run them on.
QStringList offeredWidgets(const Services& services);
// What edit mode calls the type `id`.
QString widgetName(QStringView id);
// A new item of the type config.ini calls `id`, or nullptr if there is none or it cannot run here.
ShelfWidget* createWidget(QStringView id, const ItemContext& context);
