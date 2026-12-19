#pragma once
#include <drogon/drogon.h>

class PollController : public drogon::HttpController< PollController> {
public:

	METHOD_LIST_BEGIN
		ADD_METHOD_TO(PollController::getPoll, "/api/poll", drogon::Get);
		ADD_METHOD_TO(PollController::vote, "/api/poll/vote", drogon::Post);
		ADD_METHOD_TO(PollController::getPolls, "/api/polls", drogon::Get);

		ADD_METHOD_TO(PollController::getAllpolls, "/api/admin/poll", drogon::Get);
		ADD_METHOD_TO(PollController::addPoll, "/api/admin/poll", drogon::Post);
		ADD_METHOD_TO(PollController::updatePoll, "/api/admin/poll", drogon::Put);
		ADD_METHOD_TO(PollController::deletePoll, "/api/admin/poll", drogon::Delete);
	METHOD_LIST_END


	void getPoll(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);

	void vote(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);

	
	void getAllpolls(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);

	void addPoll(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);

	void updatePoll(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);

	void deletePoll(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);

	void getPolls(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
};