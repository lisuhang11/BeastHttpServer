- Asio HTTP Server

  一个基于 Boost.Asio 和 Boost.Beast 实现的轻量级异步 HTTP 服务器，支持 GET/POST 请求处理，采用模块化设计，易于扩展业务逻辑。

  ## 项目概述

  本项目是一个简易的异步 HTTP 服务器实现，核心特点包括：

  - 基于 Boost.Asio 实现高效异步 I/O 操作
  - 使用 Boost.Beast 处理 HTTP 协议解析与构建
  - 支持 GET 和 POST 方法，可通过路由机制扩展更多端点
  - 内置连接超时管理（60 秒无活动自动关闭连接）
  - 采用单例模式管理业务逻辑（LogicSystem），便于路由注册与管理

  ## 环境要求

  - 编译器：支持 C++17 及以上标准（GCC、Clang、MSVC 等）
  - Boost 库：1.70 及以上版本，需包含以下模块：
    - boost.asio（异步 I/O 核心）
    - boost.beast（HTTP 协议处理）
    - boost.url（URL 解析与参数处理）

  ## 编译与运行

  ### 编译命令

  g++ -std=c++17 main.cpp HttpServer.cpp HttpConnection.cpp LogicSystem.cpp -o http_server -lboost_system -lboost_url

  ### 运行服务器

  ./http_server

  服务器默认在 8080 端口启动，可通过 [http://localhost:8080](http://localhost:8080/) 访问。

  ## 项目结构

  | 文件                                  | 功能说明                                                     |
  | ------------------------------------- | ------------------------------------------------------------ |
  | HttpServer.h / HttpServer.cpp         | 服务器核心类，负责监听端口、接受客户端连接，并启动连接处理流程 |
  | HttpConnection.h / HttpConnection.cpp | 处理单个 HTTP 连接，包括请求读取、解析、响应构建与发送，以及超时管理 |
  | LogicSystem.h / LogicSystem.cpp       | 业务逻辑层，管理 GET/POST 路由与对应的处理器函数             |
  | Singleton.h                           | 单例模式模板，用于 LogicSystem 的全局唯一实例管理            |
  | main.cpp                              | 程序入口，注册默认路由、初始化并启动服务器                   |

  ## 功能说明

  ### 内置路由示例

  服务器启动时默认注册以下路由，可直接测试：

  | 方法 | 路径   | 功能                               |
  | ---- | ------ | ---------------------------------- |
  | GET  | /      | 返回服务器欢迎信息及支持的端点列表 |
  | GET  | /hello | 返回 "Hello, World!" 及当前时间戳  |
  | GET  | /info  | 返回服务器版本及框架信息           |
  | POST | /echo  | 回声功能，返回 POST 请求体内容     |

  ### 扩展新路由

  通过 LogicSystem 的 registerGet 和 registerPost 方法可轻松扩展新路由，示例如下：

  // 注册新的 GET 路由LogicSystem::getInstance ().registerGet ("/user", [](std::shared_ptr<HttpConnection> conn) {// 构建响应内容std::string response = R"({"name": "test","age": 18})";// 发送响应（状态码 200，内容类型 JSON）conn->sendResponse (boost::beast::http::status::ok, "application/json; charset=utf-8", response);});

  // 注册新的 POST 路由LogicSystem::getInstance ().registerPost ("/submit", [](std::shared_ptr<HttpConnection> conn) {// 获取 POST 请求体std::string requestBody = conn->getRequestBody ();// 处理请求体（示例：直接返回）std::string response = "{"received":" + requestBody + "}";conn->sendResponse (boost::beast::http::status::ok, "application/json; charset=utf-8", response);});

  ## 使用示例

  ### 测试 GET 请求

  # 访问根路径

  curl <http://localhost:8080/>

  # 访问 /hello

  curl <http://localhost:8080/hello>

  /hello 响应示例：{"message": "Hello, World!","timestamp": "1690000000"}

  ### 测试 POST 请求

  # 测试 /echo 接口

  curl -X POST -d "test content" <http://localhost:8080/echo>

  响应示例：{"echo": "test content","method": "POST","url": "/echo"}

  ## 注意事项

  - 服务器默认使用短连接（keep-alive 关闭），每次请求处理完成后关闭连接
  - 连接超时时间为 60 秒，超时后自动关闭连接释放资源
  - 如需修改监听端口，可在 main.cpp 中调整 port 变量的值
  - 生产环境使用需补充：
    - 完善的错误日志系统
    - 请求大小限制（防止恶意大请求）
    - 并发连接数控制
    - 安全措施（如输入验证、防 XSS 等）