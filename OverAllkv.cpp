#include <iostream>
#include <string>

#include "OverAllkv.h"
#include "pwDataGroup.h"
#include "UserGroup.h"
#include "DLinkedList.h"

#pragma comment(lib,"DoubleLinkedList.lib")

//两张表和各全局变量的定义
DoubleList<UserGroup> users((int)Max_User);
DoubleList<pwDataGroup> pwdata((int)Max_Password);

int userCount = 0;  //用户数量
int pasCount = 0;   //表长度
int LoginStatus = -1; //当前登录用户的状态，-1 表示未登录
int userUid = 000;  //记录当前登录用户的UID，登出重置000

int LocateUserByUsers(const std::string& username) {                           //按用户名在用户组查找
    int index = 0;
    for (auto* p = users.Begin(); !users.AtEnd(p); p = users.Next(p)) {
        if (p->data.GetName() == username)
            return index;
        index++;
    }
    return -1;
}

int LocateUserByUid(int uid) {                                                 //按 UID 在用户组查找
    int index = 0;
    for (auto* p = users.Begin(); !users.AtEnd(p); p = users.Next(p)) {
        if (p->data.GetUid() == uid)
            return index;
        index++;
    }
    return -1;
}

int LocatePasswordBySeq(const int& ID) {                                       //按 UID 在密码表查找
    int index = 0;
    for (auto* p = pwdata.Begin(); !pwdata.AtEnd(p); p = pwdata.Next(p)) {
        if (p->data.GetUid() == ID)
            return index;
        index++;
    }
    return -1;
}

int LocateMyDataBySeq(int seq) {                                               //我的第 seq 条对应表里下标
    int shown = 0, index = 0;
    for (auto* p = pwdata.Begin(); !pwdata.AtEnd(p); p = pwdata.Next(p)) {
        if (p->data.GetUid() != userUid) {
            index++;
            continue;               
        }
        if (++shown == seq)
            return index;
        index++;
    }
    return -1;
}

int Length() {                                                                 //返回密码表长度
    return pwdata.Length();     
}

int Empty() {                                                                  //密码表是否为空return1
    return pwdata.Empty() ? 1 : 0;
}

void PrintLineData(const pwDataGroup& item, bool showUid) {                    //打印一行密码数据
    std::string showkey = item.GetKey();     //拷贝一份来解密，不动表里存的密文
    if (!showkey.empty())
        encryptDecrypt(&showkey[0]);
    std::cout << "|————" << item.GetUsername() << '\n'
        << "  |——" << item.GetUrl() << '\n'
        << "  |——key:" << toHex(item.GetKey()) << "(" << showkey << ")" << std::endl;
    if (showUid)
        std::cout << "  |_UID:" << item.GetUid() << std::endl;
    std::cout << std::endl;
}

void PrintUserData() {                                                         //打印用户组所有信息
    if (LoginStatus != RULE_ADMIN) {
        std::cout << "[INFO] - Rule error!\n";
        system("pause");
        return;
    }
    users.ForEach([](const UserGroup& u) { PrintLineUser(u); });  //只读遍历，正好走 ForEach
}

void ListData() {                                                              //列出数据admin 列全部user只列自己的
    bool seeAll = (LoginStatus == RULE_ADMIN);
    int shown = 0;
    for (auto* p = pwdata.Begin(); !pwdata.AtEnd(p); p = pwdata.Next(p)) {
        if (!seeAll && p->data.GetUid() != userUid)
            continue;                       //不是自己的数据跳过
        if (!seeAll)
            std::cout << "[" << shown + 1 << "] ";  
        PrintLineData(p->data, seeAll);    //admin 带ID，user不带
        shown++;
    }
    if (shown == 0)
        std::cout << (seeAll ? "数据表是空的。" : "你还没有存储任何数据。") << std::endl;
    else
        std::cout << "共 " << shown << " 条。" << std::endl;
}
