#pragma once

#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QObject>

// Calls `handle` with the reply to `call`, or with its error, unless `context` is gone by then.
template <typename Handle>
void onReply(const QDBusPendingCall& call, QObject* context, Handle handle)
{
    auto* watcher = new QDBusPendingCallWatcher(call, context);
    QObject::connect(watcher, &QDBusPendingCallWatcher::finished, context, [watcher, handle] {
        watcher->deleteLater();
        handle(watcher->reply());
    });
}
