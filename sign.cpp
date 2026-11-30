#include <qstring>
#include <cstring>
#include <cstdlib>
#include <QDebug>
#include <QMessageBox>
#include <QByteArray>
#include <QKeySequence>
#include <QShortcut>

#include "UserGroup.h"
#include "OverAllkv.h"
#include "DLinkedList.h"
#include "sign.h"
#include "ui_sign.h"

Sign::Sign(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Sign)
{
    ui->setupUi(this);
    QShortcut* Esc =  new QShortcut(QKeySequence(Qt::Key_Escape),this);
    connect(Esc,&QShortcut::activated,this,&Sign::close);
    connect(ui->Input_username,&QLineEdit::returnPressed,this,[=](){
        ui->Input_password->setFocus();
    });
    connect(ui->Input_password,&QLineEdit::returnPressed,this,[=](){
        ui->Input_again->setFocus();
    });
    connect(ui->Input_again,&QLineEdit::returnPressed,this,&Sign::on_Finish_Button_clicked);
    ui->Input_username->setFocus();
}

Sign::~Sign()
{
    delete ui;
}

void Sign::on_Finish_Button_clicked()
{

    QString InputName = ui->Input_username->text();
    QString InputKey = ui->Input_password->text();
    QString InputAgain = ui->Input_again->text();

    if (InputName.isEmpty() || InputKey.isEmpty() || InputAgain.isEmpty()) {
        QMessageBox::warning(this, "WARN", "Username or password cannot be empty.");
        return;
    }

    if (userCount >= Max_User) {
        QMessageBox::warning(this,"WARN","Sorry! user max");
        return;
    }

    if (users.FindIf([&](const UserGroup& u) { return u.GetName() == InputName; })) {
        QMessageBox::warning(this,"WARN","Username already exisit！");
        return;
    }

    QString key = InputKey;
    QString k = InputAgain;
    if (key != k) {
        QMessageBox::warning(this,"INFO","Passwerd error! try again.");
        return;
    }

    if (!key.isEmpty()){
        QByteArray be = key.toUtf8();
        encryptDecrypt(be.data());
        key = QString::fromUtf8(be);
    }

    const int newUid = uidCount();
    if (newUid < 0) {                       // 9001..9999 的编号用尽了
        QMessageBox::warning(this, "ERROR", "No free UID left!");
        return;
    }

    UserGroup newUser;
    newUser.SetName(InputName.toStdString());
    newUser.SetKey(key.toStdString());
    newUser.SetRule(RULE_USER);
    newUser.SetUid(newUid);


    if (!users.PushBack(newUser)) {
        QMessageBox::warning(this,"ERROR","Failed to add user to list.");
        return;
    }

    userCount++;
    // 这里不要碰 LoginStatus / userUid：登录态由调用方决定
    //（Login 走注册后自己 new Menu，Menu 构造函数会按 (uid, rule) 写入全局）
    outFile();
    QMessageBox::information(this,"INFO","Registration succeeded!");
    emit SignSuccess(newUser.GetUid(),newUser.GetRule());

    ui->Input_username->clear();
    ui->Input_again->clear();
    ui->Input_password->clear();
    this->close();

}

