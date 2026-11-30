#include "Menu.h"
#include "ui_Menu.h"
#include "OverAllkv.h"
#include "Login.h"
#include "sign.h"

#include <QMessageBox>
#include <QInputDialog>
#include <QByteArray>
#include <QFont>
#include <QShortcut>
#include <QKeySequence>
#include <QStackedWidget>
#include <QTableWidget>
#include <QAbstractItemView>
#include <QHeaderView>
#include <QLineEdit>
#include <QLabel>
#include <QCheckBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QDialog>
#include <QSpinBox>
#include <QDialogButtonBox>
#include <QGuiApplication>
#include <QClipboard>
#include <QStringList>

/* 一点约定：
 *   链表对外给的是“下标”（0 基），Get / DeleteByPos / Insert 要的是“位序”（1 基），
 *   所以凡是拿 selectedIndex() 的下标去调链表，一律 idx + 1；界面上给用户看的序号也用 1 基。
 */

static QLabel* makeTitle(const QString& text, QWidget* parent)
{
    auto* label = new QLabel(text, parent);
    QFont f = label->font();
    f.setPointSize(f.pointSize() + 4);
    f.setBold(true);
    label->setFont(f);
    return label;
}

// 插入/新增对话框：withPos 为真时多一个“位置”微调框（adminMenu[3] 的按位置插入）
static bool askPasswordDialog(QWidget* parent, bool withPos, int& pos,
                              QString& site, QString& url, QString& key)
{
    QDialog dlg(parent);
    dlg.setWindowTitle(withPos ? QStringLiteral("按位置插入密码数据")
                               : QStringLiteral("新增一条密码数据"));

    auto* form = new QFormLayout;

    QSpinBox* spin = nullptr;
    if (withPos) {
        spin = new QSpinBox(&dlg);
        spin->setRange(1, pwdata.Length() + 1);      // 1 基位序，允许多一位表示尾插
        spin->setValue(pwdata.Length() + 1);
        form->addRow(QStringLiteral("位置"), spin);
    }

    auto* editSite = new QLineEdit(&dlg);
    auto* editUrl  = new QLineEdit(&dlg);
    auto* editKey  = new QLineEdit(&dlg);
    editKey->setEchoMode(QLineEdit::Password);
    form->addRow(QStringLiteral("站点 / 用户名"), editSite);
    form->addRow(QStringLiteral("URL"), editUrl);
    form->addRow(QStringLiteral("密码"), editKey);

    auto* box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    auto* lay = new QVBoxLayout(&dlg);
    lay->addLayout(form);
    lay->addWidget(box);

    QObject::connect(box, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(box, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() != QDialog::Accepted)
        return false;

    if (spin)
        pos = spin->value();
    site = editSite->text().trimmed();
    url  = editUrl->text().trimmed();
    key  = editKey->text();
    return true;
}

Menu::Menu(int uid, int rule, QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Menu)
    , _uid(uid)
    , _rule(rule)
{
    ui->setupUi(this);

    // 导航按钮的选中态：当前页加粗，一眼能看出在哪一页
    setStyleSheet(QStringLiteral("QPushButton:checked { font-weight: bold; }"));

    ui->StackPages->addWidget(buildAccountPage());   // 0
    ui->StackPages->addWidget(buildMinePage());      // 1
    ui->StackPages->addWidget(buildUsersPage());     // 2
    ui->StackPages->addWidget(buildAllPassPage());   // 3

    const bool isAdmin = (_rule == RULE_ADMIN);
    ui->ButNavUsers->setVisible(isAdmin);            // adminMenu[2][4][6][8] 只给管理员
    ui->ButNavAllPass->setVisible(isAdmin);          // adminMenu[1][3][5][7] 只给管理员
    ui->LabelUser->setText(isAdmin ? QStringLiteral("管理员") : QStringLiteral("普通用户"));

    connect(ui->ButNavAccount, &QPushButton::clicked, this, [this] { showPage(0); });
    connect(ui->ButNavMine,    &QPushButton::clicked, this, [this] { showPage(1); });
    connect(ui->ButNavUsers,   &QPushButton::clicked, this, [this] { showPage(2); });
    connect(ui->ButNavAllPass, &QPushButton::clicked, this, [this] { showPage(3); });
    connect(ui->ButLogout,     &QPushButton::clicked, this, [this] { logout(); });

    auto* esc = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(esc, &QShortcut::activated, this, &Menu::close);

    showPage(0);
}

Menu::~Menu()
{
    delete ui;
}

QTableWidget* Menu::makeTable(QWidget* parent, const QStringList& headers, int stretchCol) const
{
    auto* table = new QTableWidget(parent);
    table->setColumnCount(int(headers.size()));
    table->setHorizontalHeaderLabels(headers);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    if (stretchCol >= 0 && stretchCol < int(headers.size()))   // 只让内容最长的那列吃掉剩余宽度
        table->horizontalHeader()->setSectionResizeMode(stretchCol, QHeaderView::Stretch);
    table->setAlternatingRowColors(true);
    return table;
}

void Menu::showPage(int index)
{
    ui->StackPages->setCurrentIndex(index);

    ui->ButNavAccount->setChecked(index == 0);
    ui->ButNavMine->setChecked(index == 1);
    ui->ButNavUsers->setChecked(index == 2);
    ui->ButNavAllPass->setChecked(index == 3);

    switch (index) {
    case 0: refreshAccount(); break;
    case 1: refreshMine();    break;
    case 2: refreshUsers();   break;
    case 3: refreshAll();     break;
    default: break;
    }
}

// ———————————————————— 0 账号：userMenu[1] / userMenu[6] ————————————————————

QWidget* Menu::buildAccountPage()
{
    auto* page = new QWidget;
    auto* lay  = new QVBoxLayout(page);

    lay->addWidget(makeTitle(QStringLiteral("账号信息"), page));

    LabelAccount = new QLabel(page);
    LabelAccount->setWordWrap(true);
    LabelAccount->setTextInteractionFlags(Qt::TextSelectableByMouse);
    lay->addWidget(LabelAccount);

    lay->addSpacing(16);

    auto* row      = new QHBoxLayout;
    auto* butSave  = new QPushButton(QStringLiteral("立即保存到文件"), page);
    auto* butDereg = new QPushButton(QStringLiteral("注销该账号"), page);
    row->addWidget(butSave);
    row->addWidget(butDereg);
    row->addStretch(1);
    lay->addLayout(row);
    lay->addStretch(1);

    if (_rule == RULE_ADMIN) {          // CLI 里同样拦着：pos == 0 的管理员不能删自己
        butDereg->setEnabled(false);
        butDereg->setToolTip(QStringLiteral("管理员账号不能注销"));
    }

    connect(butSave, &QPushButton::clicked, this, [this] {
        outFile();
        QMessageBox::information(this, QStringLiteral("INFO"),
                                 QStringLiteral("已写入 users.txt / data.txt。"));
    });

    connect(butDereg, &QPushButton::clicked, this, [this] {
        if (QMessageBox::question(this, QStringLiteral("确认"),
                                  QStringLiteral("注销后该账号及其全部密码数据都会被删除，继续？"),
                                  QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes)
            return;

        UserGroup deleted;
        if (!users.DeleteByUid(userUid, deleted)) {
            QMessageBox::warning(this, QStringLiteral("ERROR"),
                                 QStringLiteral("当前登录用户不存在。"));
            return;
        }

        userCount--;
        const int removed = pwdata.DeleteAllByUid(deleted.GetUid());   // 自己的数据一起清掉
        pasCount -= removed;
        outFile();
        backToLogin();
    });

    return page;
}

void Menu::refreshAccount()
{
    if (!LabelAccount)
        return;

    auto* p = users.LocateByUid(userUid);
    if (!p) {
        LabelAccount->setText(QStringLiteral("当前登录用户不存在。"));
        return;
    }
    LabelAccount->setText(PrintLineUser(p->data));      // 直接复用已有的打印函数
}

// ———————————————————— 1 我的密码：userMenu[2][3][4] ————————————————————

QWidget* Menu::buildMinePage()
{
    auto* page = new QWidget;
    auto* lay  = new QVBoxLayout(page);

    lay->addWidget(makeTitle(QStringLiteral("我的密码"), page));

    auto* top = new QHBoxLayout;
    EditSearchMine = new QLineEdit(page);
    EditSearchMine->setPlaceholderText(QStringLiteral("按站点 / URL 过滤"));
    EditSearchMine->setClearButtonEnabled(true);
    CheckRevealMine = new QCheckBox(QStringLiteral("显示明文"), page);
    top->addWidget(EditSearchMine, 1);
    top->addWidget(CheckRevealMine);
    lay->addLayout(top);

    TableMine = makeTable(page, { QStringLiteral("#"), QStringLiteral("站点"),
                                  QStringLiteral("URL"), QStringLiteral("密码") }, 2);
    lay->addWidget(TableMine, 1);

    auto* bottom  = new QHBoxLayout;
    auto* butAdd  = new QPushButton(QStringLiteral("新增"), page);
    auto* butDel  = new QPushButton(QStringLiteral("删除选中"), page);
    auto* butCopy = new QPushButton(QStringLiteral("复制密码"), page);
    bottom->addWidget(butAdd);
    bottom->addWidget(butDel);
    bottom->addWidget(butCopy);
    bottom->addStretch(1);
    lay->addLayout(bottom);

    connect(EditSearchMine,  &QLineEdit::textChanged, this, [this] { refreshMine(); });
    connect(CheckRevealMine, &QCheckBox::toggled,     this, [this] { refreshMine(); });

    // userMenu[3]：插入我的密码数据（UID 只认登录态）
    connect(butAdd, &QPushButton::clicked, this, [this] {
        QString site, url, key;
        int pos = 0;
        if (!askPasswordDialog(this, false, pos, site, url, key))
            return;
        if (site.isEmpty() || key.isEmpty()) {
            QMessageBox::warning(this, QStringLiteral("WARN"),
                                 QStringLiteral("站点和密码不能为空。"));
            return;
        }

        pwDataGroup item;
        item.SetUsername(site.toStdString());
        item.SetUrl(url.toStdString());
        item.SetKey(hideKey(key));      // 入库前加密
        item.SetUid(userUid);           // 不让填别人的 UID

        if (!pwdata.PushBack(item)) {
            QMessageBox::warning(this, QStringLiteral("ERROR"),
                                 QStringLiteral("数据表已满，插入失败。"));
            return;
        }
        pasCount++;
        outFile();
        refreshMine();
    });

    // userMenu[4]：按位置删除我的数据
    connect(butDel, &QPushButton::clicked, this, [this] {
        const int idx = selectedIndex(TableMine);
        if (idx < 0) {
            QMessageBox::information(this, QStringLiteral("INFO"),
                                     QStringLiteral("先选中一行。"));
            return;
        }

        pwDataGroup x;
        if (!pwdata.Get(idx + 1, x) || x.GetUid() != userUid) {   // 兜底：只删自己的
            QMessageBox::warning(this, QStringLiteral("ERROR"),
                                 QStringLiteral("只能删除自己的数据。"));
            return;
        }

        if (QMessageBox::question(this, QStringLiteral("确认"),
                                  QStringLiteral("删除 %1 这条数据？")
                                      .arg(QString::fromStdString(x.GetUsername())),
                                  QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes)
            return;

        if (!pwdata.DeleteByPos(idx + 1, x)) {
            QMessageBox::warning(this, QStringLiteral("ERROR"),
                                 QStringLiteral("删除失败：位置无效。"));
            return;
        }
        pasCount--;
        outFile();
        refreshMine();
    });

    connect(butCopy, &QPushButton::clicked, this, [this] {
        const int idx = selectedIndex(TableMine);
        if (idx < 0)
            return;
        pwDataGroup x;
        if (!pwdata.Get(idx + 1, x))
            return;
        QGuiApplication::clipboard()->setText(revealKey(x.GetKey()));
    });

    return page;
}

void Menu::refreshMine()
{
    if (!TableMine)
        return;

    const QString filter = EditSearchMine->text().trimmed();
    const bool reveal    = CheckRevealMine->isChecked();

    TableMine->setRowCount(0);

    int idx = 0, shown = 0;
    for (auto* p = pwdata.Begin(); !pwdata.AtEnd(p); p = pwdata.Next(p), ++idx) {
        if (p->data.GetUid() != userUid)                            // userMenu[2]：只看自己的
            continue;

        const QString site = QString::fromStdString(p->data.GetUsername());
        const QString url  = QString::fromStdString(p->data.GetUrl());
        if (!filter.isEmpty()
            && !site.contains(filter, Qt::CaseInsensitive)
            && !url.contains(filter, Qt::CaseInsensitive))
            continue;

        const int row = TableMine->rowCount();
        TableMine->insertRow(row);

        auto* c0 = new QTableWidgetItem(QString::number(++shown));
        c0->setData(Qt::UserRole, idx);          // 记住绝对下标，删除时不靠重新数
        TableMine->setItem(row, 0, c0);
        TableMine->setItem(row, 1, new QTableWidgetItem(site));
        TableMine->setItem(row, 2, new QTableWidgetItem(url));
        TableMine->setItem(row, 3, new QTableWidgetItem(
            reveal ? revealKey(p->data.GetKey())
                   : QString::fromStdString(toHex(p->data.GetKey()))));   // 不勾就显示 hex 密文
    }
}

// ———————————————————— 2 用户管理：adminMenu[2][4][6][8] ————————————————————

QWidget* Menu::buildUsersPage()
{
    auto* page = new QWidget;
    auto* lay  = new QVBoxLayout(page);

    lay->addWidget(makeTitle(QStringLiteral("用户管理"), page));

    TableUsers = makeTable(page, { QStringLiteral("用户名"), QStringLiteral("角色"),
                                   QStringLiteral("UID") }, 0);
    lay->addWidget(TableUsers, 1);

    auto* bottom = new QHBoxLayout;
    auto* butAdd  = new QPushButton(QStringLiteral("新增用户"), page);
    auto* butDel  = new QPushButton(QStringLiteral("删除选中"), page);
    auto* butFind = new QPushButton(QStringLiteral("按用户名查询"), page);
    bottom->addWidget(butAdd);
    bottom->addWidget(butDel);
    bottom->addWidget(butFind);
    bottom->addStretch(1);
    lay->addLayout(bottom);

    // adminMenu[4]：插入用户数据 —— 直接复用注册窗口
    connect(butAdd, &QPushButton::clicked, this, [this] {
        auto* signWin = new Sign();
        signWin->setAttribute(Qt::WA_DeleteOnClose);
        connect(signWin, &Sign::SignSuccess, this, [this](int, int) {
            LoginStatus = _rule;        // Sign 里写死了 LoginStatus = 1，这里把管理员身份补回来
            refreshUsers();
        });
        signWin->show();
    });

    // adminMenu[6]：按位置/UID 删除用户数据（连带删掉该用户的密码）
    connect(butDel, &QPushButton::clicked, this, [this] {
        const int row = TableUsers->currentRow();
        if (row < 0) {
            QMessageBox::information(this, QStringLiteral("INFO"),
                                     QStringLiteral("先选中一行。"));
            return;
        }

        auto* it = TableUsers->item(row, 0);
        if (!it)
            return;

        const int idx  = it->data(Qt::UserRole).toInt();
        const int rule = it->data(Qt::UserRole + 1).toInt();
        if (rule == RULE_ADMIN) {          // 和 CLI 一样：管理员账号不让删
            QMessageBox::warning(this, QStringLiteral("WARN"),
                                 QStringLiteral("管理员账号不能删除！"));
            return;
        }

        UserGroup u;
        if (!users.Get(idx + 1, u))
            return;

        if (QMessageBox::question(this, QStringLiteral("确认"),
                                  QStringLiteral("删除用户 %1 及其全部密码数据？")
                                      .arg(QString::fromStdString(u.GetName())),
                                  QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes)
            return;

        if (!users.DeleteByPos(idx + 1, u)) {
            QMessageBox::warning(this, QStringLiteral("ERROR"),
                                 QStringLiteral("删除失败：位置无效。"));
            return;
        }
        userCount--;

        const int removed = pwdata.DeleteAllByUid(u.GetUid());   // 级联
        pasCount -= removed;

        if (u.GetUid() == userUid) {           // 理论上不会发生，兜个底
            outFile();
            backToLogin();
            return;
        }

        outFile();
        refreshUsers();
        QMessageBox::information(this, QStringLiteral("INFO"),
                                 QStringLiteral("已删除用户，连带清除 %1 条密码数据。")
                                     .arg(removed));
    });

    // adminMenu[2]：按用户名查询用户
    connect(butFind, &QPushButton::clicked, this, [this] {
        bool ok = false;
        const QString name = QInputDialog::getText(this, QStringLiteral("按用户名查询"),
                                                   QStringLiteral("用户名："),
                                                   QLineEdit::Normal, QString(), &ok);
        if (!ok || name.trimmed().isEmpty())
            return;

        const int pos = LocateUserByUsers(name.trimmed().toStdString());
        if (pos == -1) {
            QMessageBox::information(this, QStringLiteral("查询结果"),
                                     QStringLiteral("没找到该用户。"));
            return;
        }

        UserGroup u;
        if (users.Get(pos + 1, u))
            QMessageBox::information(this, QStringLiteral("查询结果"), PrintLineUser(u));
    });

    return page;
}

void Menu::refreshUsers()
{
    if (!TableUsers)
        return;

    TableUsers->setRowCount(0);

    int idx = 0;
    for (auto* p = users.Begin(); !users.AtEnd(p); p = users.Next(p), ++idx) {   // adminMenu[8]
        const int row = TableUsers->rowCount();
        TableUsers->insertRow(row);

        auto* c0 = new QTableWidgetItem(QString::fromStdString(p->data.GetName()));
        c0->setData(Qt::UserRole, idx);
        c0->setData(Qt::UserRole + 1, p->data.GetRule());
        TableUsers->setItem(row, 0, c0);
        TableUsers->setItem(row, 1, new QTableWidgetItem(
            p->data.GetRule() == RULE_ADMIN ? QStringLiteral("管理员")
                                            : QStringLiteral("普通用户")));
        TableUsers->setItem(row, 2, new QTableWidgetItem(QString::number(p->data.GetUid())));
    }
}

// ———————————————————— 3 所有密码：adminMenu[1][3][5][7] ————————————————————

QWidget* Menu::buildAllPassPage()
{
    auto* page = new QWidget;
    auto* lay  = new QVBoxLayout(page);

    lay->addWidget(makeTitle(QStringLiteral("所有密码"), page));

    auto* top = new QHBoxLayout;
    EditSearchAll = new QLineEdit(page);
    EditSearchAll->setPlaceholderText(QStringLiteral("按站点 / URL 过滤"));
    EditSearchAll->setClearButtonEnabled(true);
    CheckRevealAll = new QCheckBox(QStringLiteral("显示明文"), page);
    top->addWidget(EditSearchAll, 1);
    top->addWidget(CheckRevealAll);
    lay->addLayout(top);

    TableAll = makeTable(page, { QStringLiteral("#"), QStringLiteral("站点"),
                                 QStringLiteral("URL"), QStringLiteral("密码"),
                                 QStringLiteral("UID") }, 2);
    lay->addWidget(TableAll, 1);

    auto* bottom   = new QHBoxLayout;
    auto* butAdd   = new QPushButton(QStringLiteral("按位置插入"), page);
    auto* butDel   = new QPushButton(QStringLiteral("删除（位置 / UID）"), page);
    auto* butQuery = new QPushButton(QStringLiteral("按 UID 查询"), page);
    bottom->addWidget(butAdd);
    bottom->addWidget(butDel);
    bottom->addWidget(butQuery);
    bottom->addStretch(1);
    lay->addLayout(bottom);

    connect(EditSearchAll,  &QLineEdit::textChanged, this, [this] { refreshAll(); });
    connect(CheckRevealAll, &QCheckBox::toggled,     this, [this] { refreshAll(); });

    // adminMenu[3]：插入密码数据（可指定位置）
    connect(butAdd, &QPushButton::clicked, this, [this] {
        QString site, url, key;
        int pos = 0;
        if (!askPasswordDialog(this, true, pos, site, url, key))
            return;
        if (site.isEmpty() || key.isEmpty()) {
            QMessageBox::warning(this, QStringLiteral("WARN"),
                                 QStringLiteral("站点和密码不能为空。"));
            return;
        }

        pwDataGroup item;
        item.SetUsername(site.toStdString());
        item.SetUrl(url.toStdString());
        item.SetKey(hideKey(key));
        item.SetUid(userUid);       // CLI 里也是按当前登录用户自动匹配

        if (!pwdata.Insert(pos, item)) {     // 位序 1 基，pos = length+1 就是尾插
            QMessageBox::warning(this, QStringLiteral("ERROR"),
                                 QStringLiteral("插入失败：位置无效或表已满。"));
            return;
        }
        pasCount++;
        outFile();
        refreshAll();
    });

    // adminMenu[5]：按位置或 UID 删除（沿用 CLI 的 >9000 判 UID）
    connect(butDel, &QPushButton::clicked, this, [this] {
        bool ok = false;
        const int v = QInputDialog::getInt(this, QStringLiteral("删除密码数据"),
                                           QStringLiteral("位置（1 基）或 UID（> 9000）："),
                                           1, 1, 999999, 1, &ok);
        if (!ok)
            return;

        pwDataGroup x;
        const bool deleted = (v > 9000) ? pwdata.DeleteByUid(v, x)
                                        : pwdata.DeleteByPos(v, x);
        if (!deleted) {
            QMessageBox::warning(this, QStringLiteral("ERROR"),
                                 QStringLiteral("删除失败：位置或 UID 无效。"));
            return;
        }
        pasCount--;
        outFile();
        refreshAll();
        QMessageBox::information(this, QStringLiteral("INFO"),
                                 QStringLiteral("已删除：%1 / UID %2")
                                     .arg(QString::fromStdString(x.GetUsername()))
                                     .arg(x.GetUid()));
    });

    // adminMenu[1]：按 UID 查询密码数据
    connect(butQuery, &QPushButton::clicked, this, [this] {
        bool ok = false;
        const int uid = QInputDialog::getInt(this, QStringLiteral("按 UID 查询"),
                                             QStringLiteral("UID："), 9000, 0, 999999, 1, &ok);
        if (!ok)
            return;

        const int pos = LocatePasswordBySeq(uid);
        if (pos == -1) {
            QMessageBox::information(this, QStringLiteral("查询结果"),
                                     QStringLiteral("该 UID 没有密码数据。"));
            return;
        }

        for (int row = 0; row < TableAll->rowCount(); ++row) {
            auto* it = TableAll->item(row, 0);
            if (it && it->data(Qt::UserRole).toInt() == pos) {
                TableAll->selectRow(row);
                TableAll->scrollToItem(it);
                break;
            }
        }
    });

    return page;
}

void Menu::refreshAll()
{
    if (!TableAll)
        return;

    const QString filter = EditSearchAll->text().trimmed();
    const bool reveal    = CheckRevealAll->isChecked();

    TableAll->setRowCount(0);

    int idx = 0, shown = 0;
    for (auto* p = pwdata.Begin(); !pwdata.AtEnd(p); p = pwdata.Next(p), ++idx) {   // adminMenu[7]
        const QString site = QString::fromStdString(p->data.GetUsername());
        const QString url  = QString::fromStdString(p->data.GetUrl());
        if (!filter.isEmpty()
            && !site.contains(filter, Qt::CaseInsensitive)
            && !url.contains(filter, Qt::CaseInsensitive))
            continue;

        const int row = TableAll->rowCount();
        TableAll->insertRow(row);

        auto* c0 = new QTableWidgetItem(QString::number(++shown));
        c0->setData(Qt::UserRole, idx);
        TableAll->setItem(row, 0, c0);
        TableAll->setItem(row, 1, new QTableWidgetItem(site));
        TableAll->setItem(row, 2, new QTableWidgetItem(url));
        TableAll->setItem(row, 3, new QTableWidgetItem(
            reveal ? revealKey(p->data.GetKey())
                   : QString::fromStdString(toHex(p->data.GetKey()))));
        TableAll->setItem(row, 4, new QTableWidgetItem(QString::number(p->data.GetUid())));
    }
}

// ———————————————————— 公共 ————————————————————

int Menu::selectedIndex(QTableWidget* table) const
{
    if (!table)
        return -1;

    const int row = table->currentRow();
    if (row < 0)
        return -1;

    auto* it = table->item(row, 0);
    if (!it)
        return -1;

    return it->data(Qt::UserRole).toInt();
}

QString Menu::revealKey(const std::string& cipher) const
{
    QByteArray be = QByteArray::fromStdString(cipher);
    if (!be.isEmpty())
        encryptDecrypt(be.data());
    return QString::fromUtf8(be);
}

std::string Menu::hideKey(const QString& plain) const
{
    QByteArray be = plain.toUtf8();
    if (!be.isEmpty())
        encryptDecrypt(be.data());
    return std::string(be.constData(), size_t(be.size()));
}

void Menu::logout()
{
    outFile();
    backToLogin();
}

void Menu::backToLogin()
{
    LoginStatus = -1;
    userUid = 0;

    auto* login = new Login();
    login->setAttribute(Qt::WA_DeleteOnClose);
    login->show();
    close();
}
