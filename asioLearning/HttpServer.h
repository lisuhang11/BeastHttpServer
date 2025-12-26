#pragma once
#include <boost/asio.hpp>
#include <iostream>
#include "HttpConnection.h"

using boost::asio::ip::tcp;

class HttpServer {
public:
	HttpServer(boost::asio::io_context& ioContext, unsigned short port);

private:
	// 异步接受新连接
	void acceptConnection();
private:

	boost::asio::io_context& m_ioContext;
	tcp::acceptor m_acceptor;
};