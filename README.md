# Password Manager KV

基于 **Qt 6 Widgets** 的 Windows 桌面密码管理器。数据层没有使用 STL 容器，而是自己实现了一个**带头哨兵的双向链表** `DoubleList`，用它充当两张「键值表」：

- `users`：用户表（用户名、密码、UID、角色）
- `pwdata`：密码表（站点、URL、密码、所属用户 UID）

登录后按角色（管理员 / 普通用户）进入不同视图，所有数据保存在程序工作目录下的 `users.txt` 与 `data.txt`。

> **⚠️ 注意**：本项目是课程/学习项目，密码只做了 **XOR 0x7F + 十六进制编码**，没有任何真正的加密强度，请不要用它保存真实密码。详见文末[安全说明](#安全说明)。

---

## 功能

### 登录与注册

- 用户名 + 密码登录，支持「显示密码」、回车提交、上下方向键切换输入框。
- 注册新账号：两次密码一致性校验、用户名查重、用户数上限校验。
- 登录成功后进入主界面；注销/退出后回到登录窗口。

### 普通用户

| 页面 | 能力 |
| --- | --- |
| 账号 | 查看用户名 / UID / 角色；手动「立即保存到文件」；注销当前账号（级联删除自己的全部密码数据） |
| 我的密码 | 表格展示自己的密码（序号 / 站点 / URL / 密码）；按站点或 URL 实时过滤；「显示明文」切换；新增、删除选中、复制密码到剪贴板 |

### 管理员

管理员拥有普通用户的全部页面，另加两个管理页：

| 页面 | 能力 |
| --- | --- |
| 用户管理 | 用户列表（用户名 / 角色 / UID）；新增用户（复用注册窗口）；删除用户（连带清除其密码数据）；按用户名查询 |
| 所有密码 | 全部用户的密码列表（含 UID）；搜索过滤；明文切换；按位置插入；按位置或 UID 删除；按 UID 查询并定位到表格行 |

管理员的账号受保护：不能注销自己，也不能被管理员在用户管理页删除。

### 快捷键

| 窗口 | 按键 | 行为 |
| --- | --- | --- |
| 登录 | `Up` / `Down` | 用户名 / 密码输入框之间切换焦点 |
| 登录 | `Enter` | 用户名 → 密码 → 触发登录 |
| 注册 | `Enter` | 依次跳到下一个输入框，最后提交 |
| 登录 / 注册 / 主界面 | `Esc` | 关闭当前窗口（主界面为关窗，不是退出登录） |

---

## 界面预览

| 登录 | 账号信息 |
| --- | --- |
| ![登录](docs/ui/01-login.png) | ![账号](docs/ui/02-account.png) |

| 我的密码 | 用户管理 | 所有密码 |
| --- | --- | --- |
| ![我的密码](docs/ui/03-mine.png) | ![用户管理](docs/ui/04-users.png) | ![所有密码](docs/ui/05-allpass.png) |

---

## 技术栈

- **语言 / 标准**：C++17
- **GUI**：Qt 6 Widgets（开发环境为 `Desktop Qt 6.12.0 MinGW 64-bit`），界面由 Qt Designer 的 `.ui` 文件描述
- **构建**：qmake（`passwordmanager.pro`）
- **容器**：自实现模板双向链表 `DoubleList<DataType>`，带哨兵头结点，支持按位序 `O(n/2)` 定位、按 UID / Name 查找、区间遍历
- **持久化**：制表符分隔的纯文本，密文字段存为大写十六进制
- **国际化**：`passwordmanager_zh_CN.ts` + `lrelease` + `embed_translations`
- **平台**：Windows（代码直接依赖 `windows.h`、`conio.h`、`_getch()`）

---

## 架构

```text
        ┌──────────┐   登录成功   ┌──────────┐
        │  Login   │ ──────────▶ │   Menu   │
        │ 登录窗口  │ ◀────────── │  主界面   │
        └────┬─────┘   登出/注销  └────┬─────┘
             │ 打开注册窗口              │
        ┌────▼─────┐  SignSuccess      │
        │   Sign   │ ─────────────────┤
        │ 注册窗口  │ （Login 收到信号后创建 Menu）
        └────┬─────┘                    │
             │                          │
             └──────────┬───────────────┘
                        │ 读写全局表
                        ▼
┌─────────────────────────────────────────────┐
│ OverAllkv.cpp                                │
│   DoubleList<UserGroup>  users               │
│   DoubleList<pwDataGroup> pwdata             │
│   登录态：userUid / LoginStatus / userCount   │
│   查询与打印：Locate* / ListData / Print*     │
└────────────────────┬────────────────────────┘
                     │
                     ▼
┌─────────────────────────────────────────────┐
│ GlobalFun.cpp                                │
│   encryptDecrypt / toHex / fromHex           │
│   inFile / outFile / initAdmin / uidCount    │
└────────────────────┬────────────────────────┘
                     ▼
              users.txt / data.txt
```

几个关键设计点：

- **全局表**：`users`、`pwdata` 在 `OverAllkv.cpp` 中定义，通过 `extern` 暴露给各个窗口，属于典型的单进程桌面应用写法。
- **模板实现随调用方编译**：`DoubleLinkedList.cpp` 被 `OverAllkv.h` 直接 `#include`，保证模板成员函数在业务代码所在的编译单元内完成实例化。
- **登录态**：`userUid` 表示当前登录用户，`LoginStatus` 保存角色；`Menu` 构造函数用传入的 `(uid, rule)` 兜底刷新这两个全局变量，因此「注册后直接进主界面」不会读到旧状态。
- **菜单映射**：主界面用 `QStackedWidget` 承载 4 个页面，页面上的按钮与早期 CLI 菜单项一一对应（`userMenu[1..6]` / `adminMenu[1..8]`），注释中保留了这层对应关系。

---

## 目录结构

```text
.
├── main.cpp                  程序入口：加载翻译、显示登录窗、读文件、按需初始化管理员
├── Login.{h,cpp,ui}          登录窗口
├── sign.{h,cpp,ui}           注册窗口
├── Menu.{h,cpp,ui}           主界面：账号 / 我的密码 / 用户管理 / 所有密码
│
├── OverAllkv.{h,cpp}         全局数据表、登录态、查询 / 打印等业务函数
├── GlobalFun.cpp             加解密、hex 转换、文件读写、initAdmin、uidCount
├── UserGroup.{h,cpp}         用户记录：name / key / uid / rule
├── pwDataGroup.{h,cpp}       密码记录：站点 / url / key / uid
│
├── DLinkedList.h             双向链表模板 DoubleList 的声明
├── DoubleLinkedList.cpp      模板实现（由 OverAllkv.h include）
├── LibData.md                链表公开接口说明
│
├── passwordmanager.pro       qmake 工程文件
├── passwordmanager_zh_CN.ts  中文翻译
├── pch.h / framework.h       预编译头与 Windows 宏
│
├── tools/gen_data.py         生成演示用 users.txt / data.txt
└── docs/ui/*.png             README 截图
```

> `build/`、`*.pro.user`、运行时生成的 `users.txt` / `data.txt` 均已被 `.gitignore` 排除。

---

## 构建与运行

### 环境要求

- Windows 10 / 11
- Qt 6.x，需包含 **Widgets** 与 **LinguistTools**（qmake、lrelease）
- 与 Qt 配套的 C++17 编译器（推荐 MinGW 64-bit，与开发环境一致）
- 可选：Qt Creator

### 方式一：Qt Creator

1. 打开 `passwordmanager.pro`。
2. 选择一个 Desktop Qt 6 + MinGW 64-bit 的 Kit。
3. 构建并运行（默认使用影子构建目录 `build/...`）。

### 方式二：命令行（qmake + MinGW）

在已配置好 Qt 环境的终端中：

```bat
qmake passwordmanager.pro
mingw32-make -j4
```

生成的程序位于 `release/` 或 `debug/` 目录（取决于 `CONFIG`）。构建过程中 `lrelease` 会编译翻译文件并嵌入 `:/i18n/` 资源。

### 关于工作目录

程序通过**相对路径**读写 `users.txt` 和 `data.txt`：

- 从 Qt Creator 运行时，工作目录通常是影子构建目录，数据文件会生成在 `build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/` 下；
- 直接双击 exe 时，工作目录是 exe 所在目录。

想让演示数据生效，请把 `users.txt` / `data.txt` 放到实际的运行工作目录中。

---

## 首次运行与默认账号

首次启动（`users.txt` 不存在或为空）时，`main()` 会调用 `initAdmin()` 创建一个管理员：

| 字段 | 值 |
| --- | --- |
| 用户名 | `admin` |
| 密码 | `123` |
| 角色 | 管理员（rule = 2） |
| UID | `9565` |

UID 由 `uidCount()` 生成，规则为 `(userCount + 234565) % 1000 + 9000`，冲突时向后寻找空位，取值范围固定在 **9001–9999**（所以理论用户上限是 999，两张表各自另有 `Max_User` / `Max_Password = 1000` 的容量上限）。

> 目前没有「修改密码」入口，默认管理员密码 `123` 只能通过直接改 `users.txt` 中的密文来变更。

---

## 数据文件格式

两个文件都是 UTF-8、制表符分隔、每行一条记录：

```text
users.txt
用户名 \t 十六进制密文 \t 角色 \t UID
admin    \t 4E4D4C       \t 2    \t 9565

data.txt
站点 \t URL \t 十六进制密文 \t 所属用户 UID
github.com \t https://github.com/login \t 4E4D4C \t 9565
```

- 角色：`1` = 普通用户，`2` = 管理员。
- 密文：明文 UTF-8 字节逐字节 `XOR 0x7F`，再转成大写十六进制（故 `"123"` → `4E4D4C`）。
- 载入：启动时 `inFile()` 读取一次；写入：登录成功、注册、新增/删除记录、注销账号、手动保存、退出登录时都会调用 `outFile()` 覆盖全量写回。

---

## 生成演示数据

```bash
python tools/gen_data.py --out . --users 30 --rows 200 --seed 1
```

参数说明：

| 参数 | 含义 |
| --- | --- |
| `--out` | 输出目录（应填程序实际的工作目录） |
| `--users` | 用户总数（含 admin），建议 ≤ 430，否则 UID 公式会绕回重号 |
| `--rows` | 密码记录总数 |
| `--seed` | 随机种子，保证可复现 |

脚本会按上面的文件格式生成 `users.txt` / `data.txt`，**注意它会覆盖目标目录中的同名文件**。生成后即可用 `admin` / `123` 登录查看效果。

---

## 安全说明

这是本项目的**主要短板**，请勿用于真实场景：

1. **加密形同虚设**：`encryptDecrypt()` 只是对每个字节异或固定常量 `0x7F`，密钥硬编码在源码里；密文又以 hex 明文写盘，拿到文件即可还原全部密码。
2. **无主密码 / 无密钥派生**：没有主密码、盐值或 KDF，用户密码本身也只做同样的异或。
3. **明文驻留内存**：表格切到「显示明文」时密码以明文存在于 `QString` / `QByteArray` 中，复制操作还会写入系统剪贴板。
4. **无完整性校验**：文件被篡改不会报错，也没有备份与恢复机制。

如果要把项目继续做下去，优先级最高的是换用成熟方案（如 Argon2id / PBKDF2 派生密钥 + AES-GCM 加密每条记录）。

---

## 已知限制

- 仅支持 Windows：`windows.h`、`conio.h`、`_getch()`、`_isatty()` 等均为 Windows 专用。
- 密码记录只能新增和删除，**不能编辑**；用户也不能修改自己的密码。
- `GlobalFun.cpp` 与 `main.cpp` 中保留了早期命令行版本的实现（已注释）。这些代码引用了旧的全局变量（如 `ruletoken`），直接取消注释无法编译，仅作历史参考。
- `DoubleLinkedList.lib` 与各头文件里的 `#pragma comment(lib, ...)` 是早期 MSVC 工程的残留；当前 qmake 构建通过源码内联模板实现，并不链接该 `.lib`。
- 全表扫描（`O(n)`）实现查询与过滤，在 1000 条内的数据量下足够，但不适合更大规模。
- 没有自动化测试，链表与业务逻辑均依赖手工验证。

## 后续可做

- 引入真正的加密与主密码（Argon2id + AES-GCM）。
- 支持编辑记录、修改密码、导入/导出。
- 为 `DoubleList` 补充单元测试，覆盖插入/删除/拷贝/移动等边界。
- 去掉 Windows 专有 API，改用 Qt 的 `QKeyEvent`、`QStandardPaths` 等实现跨平台。
- 用 `QAbstractTableModel` 替代手工刷新 `QTableWidget`，支持排序与大数据量。

---

## 参考

- [`LibData.md`](LibData.md)：`DoubleList` 的完整公开接口说明。
- [`tools/gen_data.py`](tools/gen_data.py)：演示数据生成脚本，同时是文件格式的权威示例。

本仓库未附带开源许可证，默认仅用于课程学习与交流。
