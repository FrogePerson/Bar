#pragma once
#include <drogon/drogon.h>

class PollController : public drogon::HttpController< PollController> {
public:

	METHOD_LIST_BEGIN
		ADD_METHOD_TO(PollController::getPoll, "/api/poll", drogon::Get);
		ADD_METHOD_TO(PollController::vote, "/api/poll/vote", drogon::Post);
	METHOD_LIST_END


	void getPoll(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);

	void vote(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
};