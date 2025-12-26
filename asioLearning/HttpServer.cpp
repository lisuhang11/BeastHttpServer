#include "HttpServer.h"

HttpServer::HttpServer(boost::asio::io_context& ioContext, unsigned short port): 
	m_ioContext(ioContext),
	m_acceptor(ioContext, tcp::endpoint(tcp::v4(), port)) {
	std::cout << "[HttpServer] Server started on port " << port << std::endl;
	acceptConnection();
}

void HttpServer::acceptConnection() {
    // 创建新的连接对象
    auto newConnection = std::make_shared<HttpConnection>(m_ioContext);

    // 异步接受连接
    m_acceptor.async_accept(newConnection->getSocket(),
        [this, newConnection](boost::system::error_code ec)
        {
            if (!ec)
            {
                std::cout << "[HttpServer] New connection accepted" << std::endl;
                // 启动连接处理
                newConnection->start();
            }
            else
            {
                std::cerr << "[HttpServer] Accept error: " << ec.message() << std::endl;
            }

            // 继续接受下一个连接
            acceptConnection();
        });
}


