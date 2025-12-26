#pragma once
#include "Singleton.h"
#include "HttpConnection.h"
#include <functional>
#include <map>

using HttpHandler = std::function<void(std::shared_ptr<HttpConnection> connection)>;

class LogicSystem : public Singleton<LogicSystem>
{
	friend class Singleton<LogicSystem>;
public:
	bool handleGetRequest(std::string url, std::shared_ptr<HttpConnection> connection);
	bool handlePostRequest(std::string url, std::shared_ptr<HttpConnection> connection);
	void registerGet(std::string url, HttpHandler handler);
	void registerPost(std::string url, HttpHandler handler);


	LogicSystem();
	~LogicSystem() = default;
private:

	std::map<std::string,HttpHandler> getHandlers;
	std::map<std::string, HttpHandler> postHandlers;
};

