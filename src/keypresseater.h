#ifndef KEYPRESSEATER_H
#define KEYPRESSEATER_H

#include <QKeyEvent>
#include <QObject>

class KeyPressEater : public QObject
{
    Q_OBJECT
public:
    explicit KeyPressEater(QObject *parent = nullptr);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
};

#endif // KEYPRESSEATER_H
