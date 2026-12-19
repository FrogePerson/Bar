#pragma once
#include <drogon/HttpController.h>
#include "EventService.h"
#include "ImgService.h"

class EventController : public drogon::HttpController<EventController> {
public:
	METHOD_LIST_BEGIN
		ADD_METHOD_TO(EventController::getEvents, "/api/events", drogon::Get);
		ADD_METHOD_TO(EventController::getEventById, "/api/events/{1}", drogon::Get);
		ADD_METHOD_TO(EventController::saveEvent, "/api/events", drogon::Post);

		ADD_METHOD_TO(EventController::addEvent, "/api/admin/addEvent", drogon::Post);
		ADD_METHOD_TO(EventController::changeEvent, "/api/admin/changeEvent", drogon::Post);
		ADD_METHOD_TO(EventController::deleteEvent, "/api/admin/deleteEvent", drogon::Post);
	METHOD_LIST_END

	void getEvents(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);

	void saveEvent(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);

	void addEvent(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);

	void getEventById(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, int id);

	void deleteEvent(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);

	void changeEvent(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
};