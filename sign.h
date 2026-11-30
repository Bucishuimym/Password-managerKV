#ifndef SIGN_H
#define SIGN_H

#include <QWidget>

namespace Ui {
class Sign;
}

class Sign : public QWidget
{
    Q_OBJECT

public:
    explicit Sign(QWidget *parent = nullptr);
    ~Sign();
signals:
    void SignSuccess(int uid, int rule);

private slots:
    void on_Finish_Button_clicked();

private:
    Ui::Sign *ui;
};

#endif // SIGN_H
