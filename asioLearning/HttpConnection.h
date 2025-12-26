#pragma once
#include <boost/beast.hpp>
#include <boost/asio.hpp>
#include <boost/url.hpp>
#include <boost/url/encode.hpp>
#include <map>
#include <string>
#include <cerrno>

// 前向声明业务层
class LogicSystem;

// 异步HTTP连接处理器
class HttpConnection : public std::enable_shared_from_this<HttpConnection>
{
    // 允许业务层直接访问私有成员
    friend class LogicSystem;
public:
    // 构造函数：初始化Socket和超时器
    explicit HttpConnection(boost::asio::io_context& context);

    // 获取Socket引用（供Acceptor接受连接）
    boost::asio::ip::tcp::socket& getSocket();

    // 启动连接（异步读取HTTP请求，回调入口）
    void start();

    // 设置并发送HTTP响应（供LogicSystem处理器使用）
    void sendResponse(boost::beast::http::status status, const std::string& contentType, const std::string& body);

    // 获取请求体（供LogicSystem处理器使用）
    std::string getRequestBody() const;

private:

    // 客户端通信Socket
    boost::asio::ip::tcp::socket m_socket;
    // HTTP请求缓冲区（栈上分配）
    boost::beast::flat_buffer m_buffer{ 8192 };
    // HTTP请求解析器
    boost::beast::http::request_parser<boost::beast::http::dynamic_body> m_request;
    // HTTP响应构建器
    boost::beast::http::response<boost::beast::http::dynamic_body> m_response;
    // 60秒超时定时器
    boost::beast::net::steady_timer m_deadLine;

    // GET请求的URL路径（不含参数，已解析）
    std::string m_getUrl;
    // GET请求的参数key-value对（已解码）
    std::map<std::string, std::string> m_getParameters;


    // 检查超时：超时后关闭连接
    void checkDeadLine();
    // 解析GET请求的URL和参数（URL解码）
    void parseParameters();
    // 处理HTTP请求：分发转发到业务层
    void handleRequest();
};
