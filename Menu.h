#ifndef MENU_H
#define MENU_H

#include <string>
#include <QStringList>
#include <QWidget>

class QLabel;
class QLineEdit;
class QCheckBox;
class QTableWidget;

namespace Ui {
class Menu;
}

/* 主窗口：左边导航 + 右边 QStackedWidget 四页
 *   0 账号      —— userMenu[1] 查看账号信息 / userMenu[6] 注销账号
 *   1 我的密码  —— userMenu[2][3][4]
 *   2 用户管理  —— adminMenu[2][4][6][8]（仅管理员）
 *   3 所有密码  —— adminMenu[1][3][5][7]（仅管理员）
 */
class Menu : public QWidget
{
    Q_OBJECT

public:
    explicit Menu(int uid, int rule, QWidget *parent = nullptr);
    ~Menu();

private:
    // —— 页面搭建 ——
    QWidget*      buildAccountPage();
    QWidget*      buildMinePage();
    QWidget*      buildUsersPage();
    QWidget*      buildAllPassPage();
    QTableWidget* makeTable(QWidget* parent, const QStringList& headers,
                            int stretchCol = 1) const;

    // —— 刷新 ——
    void refreshAccount();
    void refreshMine();
    void refreshUsers();
    void refreshAll();
    void showPage(int index);

    // —— 操作 ——
    void logout();
    void backToLogin();
    int  selectedIndex(QTableWidget* table) const;   // 选中行 → 链表绝对下标（0 基），未选中返回 -1
    QString     revealKey(const std::string& cipher) const;   // 密文 → 明文
    std::string hideKey(const QString& plain) const;          // 明文 → 密文

    Ui::Menu *ui;
    int _uid;
    int _rule;

    QLabel*       LabelAccount    = nullptr;   // 账号页
    QTableWidget* TableMine       = nullptr;   // 我的密码
    QLineEdit*    EditSearchMine  = nullptr;
    QCheckBox*    CheckRevealMine = nullptr;
    QTableWidget* TableUsers      = nullptr;   // 用户管理
    QTableWidget* TableAll        = nullptr;   // 所有密码
    QLineEdit*    EditSearchAll   = nullptr;
    QCheckBox*    CheckRevealAll  = nullptr;
};

#endif // MENU_H
