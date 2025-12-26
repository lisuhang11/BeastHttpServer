#include <boost/asio.hpp>
#include <iostream>
#include <string>
#include <memory>
#include <ctime>
#include "HttpConnection.h"
#include "LogicSystem.h"
#include "HttpServer.h"



int main() {
    try
    {
        // 创建IO上下文
        boost::asio::io_context ioContext;

        // 注册HTTP路由处理器
        auto& logicSystem = LogicSystem::getInstance();

        // 注册GET路由：根路径
        logicSystem.registerGet("/", [](std::shared_ptr<HttpConnection> conn) {
            // LogicSystem是友元类，可以直接访问私有成员
            std::string responseBody = R"({
    "message": "Welcome to HTTP Server",
    "version": "1.0",
    "endpoints": {
        "GET /": "This page",
        "GET /hello": "Hello world",
        "GET /info": "Server information",
        "POST /echo": "Echo POST request body"
    }
})";
            conn->sendResponse(boost::beast::http::status::ok, "application/json; charset=utf-8", responseBody);
        });

        // 注册GET路由：/hello
        logicSystem.registerGet("/hello", [](std::shared_ptr<HttpConnection> conn) {
            std::string responseBody = R"({
    "message": "Hello, World!",
    "timestamp": ")" + std::to_string(std::time(nullptr)) + R"("
})";
            conn->sendResponse(boost::beast::http::status::ok, "application/json; charset=utf-8", responseBody);
        });

        // 注册GET路由：/info
        logicSystem.registerGet("/info", [](std::shared_ptr<HttpConnection> conn) {
            std::string responseBody = R"({
    "server": "Boost HTTP Server",
    "version": "1.0",
    "framework": "Boost.Beast",
    "status": "running"
})";
            conn->sendResponse(boost::beast::http::status::ok, "application/json; charset=utf-8", responseBody);
        });

        // 注册POST路由：/echo
        logicSystem.registerPost("/echo", [](std::shared_ptr<HttpConnection> conn) {
            // 获取POST请求体
            std::string requestBody = conn->getRequestBody();

            // 构建响应
            std::string responseBody = R"({
    "echo": )" + (requestBody.empty() ? "\"\"" : "\"" + requestBody + "\"") + R"(,
    "method": "POST",
    "url": "/echo"
})";
            conn->sendResponse(boost::beast::http::status::ok, "application/json; charset=utf-8", responseBody);
        });

        // 启动HTTP服务器，监听8080端口
        unsigned short port = 8080;
        HttpServer server(ioContext, port);

        std::cout << "[Main] HTTP Server is running on http://localhost:" << port << std::endl;
        std::cout << "[Main] Press Ctrl+C to stop the server" << std::endl;

        // 运行IO上下文（阻塞直到所有工作完成）
        ioContext.run();
    }
    catch (const std::exception& e)
    {
        std::cerr << "[Main] Exception: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
