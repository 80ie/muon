#pragma once

#include <QWidget>

class Panel;
struct Config;

// The page of a New Item: the types that fit the shelf, each by icon and name.
class NewItemPage : public QWidget {
    Q_OBJECT

public:
    NewItemPage(const Panel& panel, const Config& config, QWidget* parent);

signals:
    // The user clicked the type `type`.
    void chosen(const QString& type);
};
