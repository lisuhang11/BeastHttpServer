#include "HttpConnection.h"
#include <iostream>
#include <boost/beast.hpp>
#include <boost/url.hpp>
#include <boost/url/encode.hpp>
#include "LogicSystem.h"

// 简化命名空间（简化代码）
namespace beast = boost::beast;
namespace asio = boost::asio;
namespace urls = boost::urls;
using tcp = boost::asio::ip::tcp;

// 构造函数：初始化Socket和超时定时器
HttpConnection::HttpConnection(boost::asio::io_context& context)
    : m_socket(context)
    , m_deadLine(m_socket.get_executor(), std::chrono::seconds(60)) // 60秒超时
{
}

// 获取Socket引用（供Acceptor使用）
tcp::socket& HttpConnection::getSocket()
{
    return m_socket;
}

// 启动连接（异步读取HTTP请求，回调入口）
void HttpConnection::start()
{
    auto self = shared_from_this(); // 保证回调在对象存在时执行

    // 清空缓冲区，准备接收新的请求数据
    m_buffer.consume(m_buffer.size());

    // 异步读取HTTP请求（从Socket 读取 到 缓冲区 并 解析请求）
    beast::http::async_read(m_socket, m_buffer, m_request,
        [self](beast::error_code ec, std::size_t bytesTransferred)
        {
            try
            {
                // 读取失败：客户端断开/超时/其他异常
                if (ec)
                {
                    std::cerr << "[HttpConnection] Read error: " << ec.message() << std::endl;
                    // 关闭Socket释放资源
                    beast::error_code closeEc;
                    self->m_socket.close(closeEc);
                    return;
                }

                // 未使用变量（避免警告，不影响功能）
                boost::ignore_unused(bytesTransferred);

                // 重置超时定时器
                self->checkDeadLine();

                // 读取成功，处理请求
                self->handleRequest();
            }
            catch (const std::exception& e)
            {
                std::cerr << "[HttpConnection] Read exception: " << e.what() << std::endl;
                // 异常时关闭连接
                beast::error_code closeEc;
                self->m_socket.close(closeEc);
            }
        });
}

// 检查超时：60秒未收到请求/响应则关闭连接
void HttpConnection::checkDeadLine()
{
    auto self = shared_from_this();

    // 异步等待超时
    m_deadLine.async_wait([self](beast::error_code ec)
        {
            // 超时被取消（请求已接收或响应已完成），不处理
            if (ec == asio::error::operation_aborted)
            {
                return;
            }

            // 超时发生，关闭Socket释放资源
            if (!ec)
            {
                std::cerr << "[HttpConnection] Connection timeout (60s), close socket" << std::endl;
                beast::error_code closeEc;
                self->m_socket.close(closeEc);
            }
            else
            {
                std::cerr << "[HttpConnection] Timer error: " << ec.message() << std::endl;
            }
        });
}

// 解析GET请求的URL和参数（URL解码，修复原大小写问题）
void HttpConnection::parseParameters()
{
    try
    {
        // 解析目标URL
        urls::url originalUrl(m_request.get().target());

        // 获取路径部分（不含参数），例如 /user/login?name=test 得到 /user/login
        m_getUrl = originalUrl.path();

        // 解析参数（URL解码，例如%20转换为空格等）
        for (const auto& param : originalUrl.params())
        {
            // URL解码参数键和值（param.key 和 param.value 是 pct_string_view，直接转换为字符串即可）
            std::string key(param.key);
            std::string value(param.value);
            m_getParameters.emplace(std::move(key), std::move(value));
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "[HttpConnection] Parse GET parameters error: " << e.what() << std::endl;
        m_getUrl.clear();
        m_getParameters.clear();
    }
}

// 处理HTTP请求：分发转发到业务层
void HttpConnection::handleRequest()
{
    // 响应版本号（与请求一致）
    m_response.version(m_request.get().version());
    // 强制短连接
    m_response.keep_alive(false);
    // 设置服务器标识（可选，用于调试和统计）
    m_response.set(beast::http::field::server, "GateServer/1.0");

    switch (m_request.get().method())
    {
    case beast::http::verb::get:
    {
        // 解析GET请求
        parseParameters();

        // 转交给业务层处理
        bool success = LogicSystem::getInstance().handleGetRequest(m_getUrl, shared_from_this());

        // 业务层处理失败 或 返回404
        if (!success)
        {
            sendResponse(beast::http::status::not_found, "text/plain; charset=utf-8", "URL Not Found");
            return;
        }

        // 业务层处理成功，处理器已经调用sendResponse发送响应
        return;
    }

    case beast::http::verb::post:
    {
        // 转交POST请求给业务层（业务层通过m_request.body()获取请求体）
        bool success = LogicSystem::getInstance().handlePostRequest(m_request.get().target(), shared_from_this());

        // 业务层处理失败 或 返回404
        if (!success)
        {
            sendResponse(beast::http::status::not_found, "text/plain; charset=utf-8", "URL Not Found");
            return;
        }

        // 业务层处理成功，处理器已经调用sendResponse发送响应
        return;
    }

    // 不支持的HTTP方法（PUT/DELETE/HEAD等），返回405
    default:
    {
        sendResponse(beast::http::status::method_not_allowed, "text/plain; charset=utf-8", "Method Not Allowed");
        return;
    }
    }
}

// 构建并异步发送HTTP响应
void HttpConnection::sendResponse(beast::http::status status, const std::string& contentType, const std::string& body)
{
    auto self = shared_from_this();

    // ========== 构建响应 ==========
    m_response.result(status); // 设置响应状态码
    m_response.set(beast::http::field::content_type, contentType); // 设置内容类型（含UTF-8编码）

    // 写入响应体（如果业务层已构建响应体，则body为空，否则写入）
    if (!body.empty())
    {
        beast::ostream(m_response.body()) << body;
    }

    // 自动计算响应体长度（如果未设置content_length字段，自动计算，更规范）
    m_response.prepare_payload();

    // ========== 异步发送响应 ==========
    beast::http::async_write(m_socket, m_response,
        [self](beast::error_code ec, std::size_t bytesTransferred)
        {
            // 发送完成后清理逻辑
            try
            {
                // 关闭Socket发送端（告知客户端不再发送数据）
                beast::error_code shutdownEc;
                self->m_socket.shutdown(tcp::socket::shutdown_send, shutdownEc);

                // 取消超时定时器（响应已发送，不再超时）
                self->m_deadLine.cancel();

                // 关闭Socket释放文件描述符
                beast::error_code closeEc;
                self->m_socket.close(closeEc);

                // 日志记录发送结果
                if (ec)
                {
                    std::cerr << "[HttpConnection] Write response error: " << ec.message() << std::endl;
                }
                else
                {
                    std::cout << "[HttpConnection] Send response success, bytes: " << bytesTransferred << std::endl;
                }
            }
            catch (const std::exception& e)
            {
                std::cerr << "[HttpConnection] Response cleanup exception: " << e.what() << std::endl;
            }
        });
}

// 获取请求体
std::string HttpConnection::getRequestBody() const
{
    try
    {
        auto& body = m_request.get().body();
        return beast::buffers_to_string(body.data());
    }
    catch (const std::exception& e)
    {
        std::cerr << "[HttpConnection] Get request body error: " << e.what() << std::endl;
        return "";
    }
}
