# Email System

基于原始 Winsock 套接字编程的 C++ 邮件客户端，实现 SMTP 和 POP3 协议，使用 Qt5 图形界面和 MySQL 数据库存储。

## 功能

- **发送邮件** — 通过 SMTP 协议发送邮件，支持 AUTH LOGIN 认证
- **接收邮件** — 通过 POP3 协议接收邮件，自动去重（基于 UIDL）
- **删除邮件** — 在服务器和本地数据库同步删除
- **本地存储** — 使用 MySQL 持久化邮件和账户配置
- **图形界面** — Qt5 Widgets 界面，包含邮件列表、内容预览、撰写和设置对话框
- **后台网络操作** — 所有网络操作在后台线程运行，界面保持响应

## 技术栈

| 组件 | 技术 |
|------|------|
| 语言 | C++17 |
| 网络 | Winsock 2.2 (原始 TCP 套接字) |
| GUI | Qt5 Widgets |
| 数据库 | MySQL (C Connector) |
| 构建 | CMake 3.16+ |
| 测试 | Google Test + RapidCheck |

## 项目结构

```
├── CMakeLists.txt          # 构建配置
├── sql/
│   └── schema.sql          # 数据库建表脚本
├── src/
│   ├── main.cpp            # 程序入口
│   ├── network/
│   │   └── socket_manager.cpp
│   ├── protocol/
│   │   ├── smtp_client.cpp
│   │   ├── pop3_client.cpp
│   │   └── email_parser.cpp
│   ├── data/
│   │   └── email_store.cpp
│   ├── gui/
│   │   ├── main_window.cpp
│   │   ├── compose_dialog.cpp
│   │   ├── settings_dialog.cpp
│   │   └── network_worker.cpp
│   └── utils/
│       ├── validator.cpp
│       └── base64.cpp
├── include/                # 头文件
└── tests/                  # 单元测试
```

## 环境要求

- Windows 10/11
- MSVC 2019+ 或 MinGW-w64
- CMake 3.16+
- Qt5 (Widgets 模块)
- MySQL Server 5.7+ 及 C Connector (libmysql)

## 构建步骤

```bash
# 1. 创建数据库
mysql -u root -p < sql/schema.sql

# 2. 配置 CMake (根据实际路径调整)
mkdir build && cd build
cmake .. -DCMAKE_PREFIX_PATH="C:/Qt/5.15.2/msvc2019_64" ^
         -DMYSQL_INCLUDE_DIR="C:/Program Files/MySQL/include" ^
         -DMYSQL_LIBRARY="C:/Program Files/MySQL/lib/libmysql.lib"

# 3. 编译
cmake --build . --config Release

# 4. 运行
.\Release\EmailSystem.exe
```

## 运行测试

```bash
cd build
cmake --build . --config Debug
ctest -C Debug --output-on-failure
```

## 使用说明

1. 首次运行时，点击 **Settings** 配置 SMTP/POP3 服务器信息
2. 点击 **Compose** 撰写并发送邮件
3. 点击 **Receive** 从服务器接收新邮件
4. 选中邮件后点击 **Delete** 删除

## 协议实现细节

### SMTP
- 支持 EHLO/HELO 协商
- AUTH LOGIN 认证（Base64 编码）
- Dot-stuffing 处理
- 4xx 瞬态错误自动重试（最多 2 次）

### POP3
- USER/PASS 认证
- STAT/LIST/RETR/UIDL/DELE/QUIT 命令
- 多行响应读取与点终止符检测
- 基于 UIDL 的去重机制

## 许可证

本项目为课程作业，仅用于学习网络编程知识。
