# CFClient — Cloudflare 本地客户端

一个基于 **Qt 6 (C++)** 的跨平台 Cloudflare 管理工具，用图形界面管理域名、R2 存储桶、Zero Trust 和 Magic Networks（联网）。

## 功能

### 域名
- 活跃域名列表与概览（状态 / 套餐 / Nameserver）
- **流量分析图表**：唯一访问者、请求总数、已缓存百分比、总字节 / 已缓存字节、威胁拦截数；支持 24 小时 / 7 天 / 30 天切换；**状态码 / 国家分布饼图**（GraphQL Analytics）
- DNS 记录：列表、新增、编辑、删除，**搜索过滤、按类型筛选、BIND 格式导出 / 导入**
- 缓存管理：清除全部 / 按 URL / 前缀 / 主机名
- 设置：Under Attack 模式、开发模式、SSL 模式、Always HTTPS、HTTP/3、Brotli、IPv6、WAF、浏览器缓存 TTL
- 暂停 / 启用代理、触发激活检查

### R2 存储桶
- 存储桶列表、新建、删除、概览
- 对象：列表、上传、下载、删除
- **指标图表**：存储概览（对象数 / 数据量）+ 近 14 天**读 / 写**操作量（GraphQL Analytics）

### Zero Trust
- Access 应用：列表、新建、删除、查看策略
- 服务令牌：列表、新建、轮换、删除
- Cloudflare Tunnels：列表、新建、删除
- **WARP 连接**：查看已连接设备的虚拟 IP、撤销连接、删除设备
- 用户：列表、查看活跃会话、删除（撤销座席）

### 联网 (Magic Networks)
- GRE / IPsec 隧道：列表、新建、删除
- IP 前缀 (BYOIP)：列表
- Magic Firewall：读取 / 新增 / 删除规则
- 网络监控：配置概览
- **Mesh 网格**：交互式拓扑图（悬浮显示节点状态 / 设备内网 IP 与在线状态），节点列表、新建、Token、删除
- **路由**：私有网络路由列表、新建、删除

### Workers / Pages
- Workers 脚本列表、删除
- Pages 项目列表、删除

### Email Routing
- 启用 / 禁用、路由规则新建 / 删除、目标地址管理

### 账号与外观
- **多账号**：侧边栏下拉切换，Token 存系统钥匙串（macOS Keychain / Windows 凭据管理器 / Linux Secret Service，通过 QKeychain）
- **主题**：深色 / 浅色 / 跟随系统三种外观

## 技术栈

- C++17 / Qt 6 (Widgets + Network + Charts)
- Cloudflare REST API（`api.cloudflare.com/client/v4`）+ GraphQL Analytics API
- QKeychain（系统钥匙串 / 凭据管理器）存储 API Token
- 登录方式：User API Token（`cfut_` 前缀）或 Account API Token（`cfat_` 前缀）

## 构建

依赖：CMake ≥ 3.16、Qt 6（Widgets / Network / Charts 模块）、Git（拉取 QKeychain）。

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j8
./build/cfclient
```

macOS (Homebrew)：

```bash
brew install qt cmake
```

## API Token 权限

在 Cloudflare 控制台 → 我的资料 → API 令牌 创建 User API Token（推荐 `cfut_` 前缀），按需勾选权限：

| 功能 | 权限 |
| --- | --- |
| 域名管理 | Zone: Read、Zone: DNS Edit、Zone: Zone Settings Edit |
| 流量图表 | Analytics: Read |
| R2 | Workers R2 Storage Read / Edit |
| Zero Trust | Access: Apps and Policies、Access: Service Tokens、Cloudflare Tunnel |
| 设备 / 用户 | Zero Trust: Read |
| 联网 | Magic Transit、Network Monitoring、Addressing 相关权限 |
| Workers / Pages | Workers Scripts、Pages Read / Edit |
| Email Routing | Email Routing 相关权限 |

Token 存储在系统钥匙串 / 凭据管理器（QKeychain），不会进入代码仓库。

## 跨平台打包

`.github/workflows/build.yml` 会在 push 到 `main` 时自动构建 **macOS / Windows / Linux** 三端产物并发布到 GitHub Release（时间戳版本号）。

## 协议

MIT
