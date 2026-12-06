#include <QObject>

class OldItem : public QObject {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "muon.Item/0" FILE "oldiid.json")
};

#include "oldiid.moc"
