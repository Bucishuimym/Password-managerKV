#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""生成 Password Manager 的演示数据（users.txt / data.txt）。

文件格式必须和 GlobalFun.cpp 的 outFile()/inFile() 完全一致：
    users.txt : name \t HEX(密文) \t rule \t uid
    data.txt  : username \t url \t HEX(密文) \t uid
密文 = 明文 UTF-8 字节逐字节 XOR 0x7F，再转大写十六进制（对应 toHex / encryptDecrypt）。

用法：
    python gen_data.py --out <目录> [--users 30] [--rows 200] [--seed 1]

注意：uid 必须落在 Locate*/删除逻辑认的区间（> 9000 走 UID 分支），
      且不超过 435 个用户，否则 (userCount + 234565) % 1000 + 9000 会绕回重号。
"""

import argparse
import random
from pathlib import Path

KEY = 0x7F
ADMIN_UID_BASE = 9565          # uidCount() 在 userCount = 0 时给出的编号


def enc(plain: str) -> str:
    """明文 -> XOR 0x7F -> 大写 hex"""
    return "".join(f"{b ^ KEY:02X}" for b in plain.encode("utf-8"))


def uid_of(user_count: int) -> int:
    """复刻 GlobalFun.cpp 的 uidCount()"""
    return (user_count + 234565) % 1000 + 9000


SITES = [
    ("github.com", "https://github.com/login"),
    ("gitlab.com", "https://gitlab.com/users/sign_in"),
    ("mail.qq.com", "https://mail.qq.com"),
    ("mail.163.com", "https://mail.163.com"),
    ("taobao.com", "https://www.taobao.com"),
    ("jd.com", "https://passport.jd.com"),
    ("bilibili", "https://passport.bilibili.com"),
    ("zhihu", "https://www.zhihu.com/signin"),
    ("steam", "https://store.steampowered.com/login"),
    ("epic", "https://www.epicgames.com/id/login"),
    ("aliyun", "https://account.aliyun.com"),
    ("tencent-cloud", "https://cloud.tencent.com/login"),
    ("edu.cn", "http://jwxt.edu.cn"),
    ("library.edu.cn", "http://lib.edu.cn"),
    ("bank-icbc", "https://mybank.icbc.com.cn"),
    ("router", "http://192.168.1.1"),
    ("nas", "http://192.168.1.10:5000"),
    ("vps", "ssh://root@example.com:22"),
]

NAMES = [
    "zhangsan", "lisi", "wangwu", "zhaoliu", "sunqi", "zhouba", "wujiu", "zhengshi",
    "chenyi", "lianger", "zhangsan_feng", "xiaoming", "xiaohong", "dabai", "heitu",
]

PASSWORDS = [
    "Passw0rd!2026", "qwerty#123", "gh#2026pass", "mail#7788", "tb#buyer001",
    "jd@shopper", "bili#up2024", "edu#jwxt99", "steam*2025", "epic!2025",
    "aliyun@2026", "cloud#2026", "root@nas", "admin@router", "N3w-P@ss-2026",
]


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True, help="输出目录（放 users.txt / data.txt）")
    ap.add_argument("--users", type=int, default=30)
    ap.add_argument("--rows", type=int, default=200)
    ap.add_argument("--seed", type=int, default=1)
    args = ap.parse_args()

    if args.users > 430:
        raise SystemExit("用户数请 <= 430，否则 uid 会绕回重号")

    rnd = random.Random(args.seed)
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)

    # ---- 用户表：第 0 条是管理员，uid 起点 9565 ----
    user_lines = [f"admin\t{enc('123')}\t2\t{ADMIN_UID_BASE}"]
    accounts = [("admin", ADMIN_UID_BASE, 2)]

    for i in range(1, args.users):
        name = NAMES[i % len(NAMES)] + ("" if i < len(NAMES) else str(i))
        uid = uid_of(i)
        rule = 1
        user_lines.append(f"{name}\t{enc('pass' + str(1000 + i))}\t{rule}\t{uid}")
        accounts.append((name, uid, rule))

    # ---- 密码表：admin 多分一些，其余均摊 ----
    data_lines = []
    for i in range(args.rows):
        if i < args.rows // 3:
            owner = accounts[0]                      # admin 自己 ~1/3
        else:
            owner = accounts[1 + (i % max(1, len(accounts) - 1))]
        site, url = SITES[i % len(SITES)]
        pwd = PASSWORDS[i % len(PASSWORDS)] + ("" if i < len(PASSWORDS) else str(i))
        data_lines.append(f"{site}\t{url}\t{enc(pwd)}\t{owner[1]}")

    rnd.shuffle(data_lines)

    (out / "users.txt").write_text("\n".join(user_lines) + "\n", encoding="utf-8")
    (out / "data.txt").write_text("\n".join(data_lines) + "\n", encoding="utf-8")

    print(f"写到 {out}")
    print(f"  用户 {len(user_lines)} 条（admin + {len(user_lines) - 1} 个普通用户）")
    print(f"  密码 {len(data_lines)} 条")
    print(f"  uid 区间 {accounts[0][1]} .. {accounts[-1][1]}")


if __name__ == "__main__":
    main()
