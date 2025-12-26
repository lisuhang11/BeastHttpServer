#include "LogicSystem.h"
#include <chrono>

LogicSystem::LogicSystem() {

}

bool LogicSystem::handleGetRequest(std::string url, std::shared_ptr<HttpConnection> connection) {
	if (getHandlers.find(url) != getHandlers.end()) {
		getHandlers[url](connection);
		return true;
	}
	return false;
}

bool LogicSystem::handlePostRequest(std::string url, std::shared_ptr<HttpConnection> connection) {
	if (postHandlers.find(url) != postHandlers.end()) {
		postHandlers[url](connection);
		return true;
	}
	return false;
}

void LogicSystem::registerGet(std::string url, HttpHandler handler) {
	getHandlers.insert(std::make_pair(url, handler));
}

void LogicSystem::registerPost(std::string url, HttpHandler handler) {
	postHandlers.insert(std::make_pair(url, handler));
}
