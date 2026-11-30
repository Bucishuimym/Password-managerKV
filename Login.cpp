#include "Login.h"
#include "ui_Login.h"
#include <qstring>
#include <cstring>
#include <cstdlib>
#include <conio.h>
#include <io.h>     //_isatty
#include <cstdio>   //_fileno(stdin)
#include <QDebug>
#include <QMessageBox>
#include <QByteArray>
#include <QShortcut>
#include <QKeySequence>

#include "UserGroup.h"
#include "OverAllkv.h"
#include "DLinkedList.h"
#include "Menu.h"
#include "sign.h"

Login::Login(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::Login)
{
    ui->setupUi(this);
    QShortcut* Esc = new QShortcut(QKeySequence(Qt::Key_Escape),this);
    QShortcut* MovUp = new QShortcut(QKeySequence(Qt::Key_Up),this);
    QShortcut* MovDown = new QShortcut(QKeySequence(Qt::Key_Down),this);

    connect(MovUp,&QShortcut::activated,this,[=](){
        ui->Input_username->setFocus();
    });
    connect(MovDown,&QShortcut::activated,this,[=](){
        ui->Input_password->setFocus();
    });
    connect(ui->Input_username,&QLineEdit::returnPressed,this,[=](){
        ui->Input_password->setFocus();
    });

    connect(Esc,&QShortcut::activated,this,&Login::close);
    connect(ui->Input_password,&QLineEdit::returnPressed,this,&Login::on_Login_Button_clicked);
    connect(ui->CheckShow,&QCheckBox::toggled,this,[this](bool on){
        ui->Input_password->setEchoMode(on ? QLineEdit::Normal : QLineEdit::Password);
    });
    ui->Login_Button->setDefault(true);
    ui->Input_username->setFocus();
}

Login::~Login()
{
    delete ui;
}

int getLogout(int& outRule){
    return outRule;
}

void Login::on_Login_Button_clicked()
{
    QString InputName,
        InputKey;
    InputKey = ui->Input_password->text();
    InputName = ui->Input_username->text();
    userUid = 0;

    if(InputKey.isEmpty() || InputName.isEmpty()){
        QMessageBox::warning(this,"INFO","Username or password cannot be empty.");
        return;
    }

    QString key = InputKey;
    if (!key.isEmpty()) {
        QByteArray be = key.toUtf8();
        encryptDecrypt(be.data());
        key = QString::fromUtf8(be);
    }

    auto p = users.FindIf([&](const UserGroup& u) { return u.GetName() == InputName; });
    if (!p) {
        QMessageBox::warning(this,"ERROR","Username no found!");
        return;
    }
    if (p->data.GetKey() != key) {
        QMessageBox::warning(this,"ERROR","Password error!");
        return;
    }

    QString successMsg = QString("Login Successful Hello,%1").arg(QString::fromStdString(p->data.GetName()));
    QMessageBox::information(this, "INFO", successMsg);
    int outRule = p->data.GetRule();
    getLogout(outRule);
    LoginStatus = outRule;

    userUid = p->data.GetUid();
    PrintLineUser(p->data);

    Menu* menu = new Menu(userUid,outRule);
    menu->show();
    this->close();
    outFile();

}

void Login::on_Sign_Button_clicked()
{
    Sign* signWin = new Sign();
    signWin->setAttribute(Qt::WA_DeleteOnClose);

    connect(signWin,&Sign::SignSuccess,this,[=](int newUid,int newRule){
        this->close();

        Menu* menu = new Menu(newUid,newRule);
        menu->setAttribute(Qt::WA_DeleteOnClose);
        menu->show();
    });

    signWin->show();
}

