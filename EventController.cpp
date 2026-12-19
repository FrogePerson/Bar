#include "EventController.h"

void EventController::getEvents(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {

	auto events = EventService::GetInstance().getEvents();

	Json::Value jsonArray(Json::arrayValue);
	for (const auto& event : events) {
		jsonArray.append(event.toJson());
	}

	auto resp = drogon::HttpResponse::newHttpJsonResponse(jsonArray);

	callback(resp);
}


void EventController::getEventById(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, int id) {
    auto eventOpt = EventService::GetInstance().getEventById(id);

    if (!eventOpt) {
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k404NotFound);
        callback(resp);
        return;
    }

    auto resp = drogon::HttpResponse::newHttpJsonResponse(eventOpt->toJson());
    callback(resp);
}


void EventController::saveEvent(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
	auto resp = drogon::HttpResponse::newHttpResponse();
	resp->setStatusCode(drogon::k400BadRequest);
	callback(resp);
}

namespace {
    std::string normalizeEventTimestamp(std::string raw) {
        for (char& c : raw) {
            if (c == 'T') c = ' ';
        }
        if (raw.size() == 16) {
            raw += ":00";
        }
        return raw;
    }

    bool parseEventRecommended(const drogon::SafeStringMap<std::string>& params) {
        auto it = params.find("recommended");
        if (it == params.end()) return false;
        const std::string& v = it->second;
        return v == "true" || v == "1" || v == "on" || v == "TRUE";
    }
} // namespace

void EventController::addEvent(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        drogon::MultiPartParser fileUpload;
        if (fileUpload.parse(req) != 0) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Ошибка парсинга формы");
            callback(resp);
            return;
        }

        auto params = fileUpload.getParameters();
        auto files = fileUpload.getFiles();

        std::string name = params["name"];
        std::string description = params["description"];
        std::string rawDate = normalizeEventTimestamp(params["event_date"]);
        bool recommended = parseEventRecommended(params);

        if (name.empty() || rawDate.empty()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Название и дата события обязательны");
            callback(resp);
            return;
        }

        std::string imageUrl = "/img/dish-placeholder.png";
        if (!files.empty() && files[0].fileLength() > 0) {
            imageUrl = ImgService::SaveImg(files[0]);
        }

        auto client = drogon::app().getDbClient();
        auto res = client->execSqlSync(
            "INSERT INTO events (name, event_date, image_url, description, recommended) "
            "VALUES ($1, $2::timestamp, $3, $4, $5) "
            "RETURNING id, to_char(event_date, 'DD.MM.YYYY HH24:MI') AS formatted_date",
            name, rawDate, imageUrl, description, recommended
        );

        Json::Value ret;
        ret["id"] = res[0]["id"].as<int>();
        ret["name"] = name;
        ret["event_date"] = res[0]["formatted_date"].as<std::string>();
        ret["imageUrl"] = imageUrl;
        ret["description"] = description;
        ret["recommended"] = recommended;

        auto resp = drogon::HttpResponse::newHttpJsonResponse(ret);
        resp->setStatusCode(drogon::k201Created);
        callback(resp);
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in addEvent: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in addEvent: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k400BadRequest);
        callback(resp);
    }
}

void EventController::changeEvent(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        drogon::MultiPartParser fileUpload;
        if (fileUpload.parse(req) != 0) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            callback(resp);
            return;
        }

        auto params = fileUpload.getParameters();
        auto files = fileUpload.getFiles();

        int id = std::stoi(params["id"]);
        std::string name = params["name"];
        std::string description = params["description"];
        std::string rawDate = normalizeEventTimestamp(params["event_date"]);
        bool recommended = parseEventRecommended(params);

        if (id <= 0 || name.empty() || rawDate.empty()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            callback(resp);
            return;
        }

        std::string imageUrl;
        if (!files.empty() && files[0].fileLength() > 0) {
            imageUrl = ImgService::SaveImg(files[0]);
        }

        auto client = drogon::app().getDbClient();
        auto res = client->execSqlSync(
            "UPDATE events "
            "SET name = $1, "
            "    event_date = $2::timestamp, "
            "    image_url = CASE WHEN $3 <> '' THEN $3 ELSE image_url END, "
            "    description = $4, "
            "    recommended = $5 "
            "WHERE id = $6",
            name, rawDate, imageUrl, description, recommended, id
        );

        if (res.affectedRows() == 0) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            callback(resp);
            return;
        }

        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k200OK);
        callback(resp);
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in changeEvent: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in changeEvent: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k400BadRequest);
        callback(resp);
    }
}

void EventController::deleteEvent(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        drogon::MultiPartParser fileUpload;
        int id = 0;

        if (fileUpload.parse(req) == 0 && fileUpload.getParameters().count("id")) {
            id = std::stoi(fileUpload.getParameters().at("id"));
        }
        else if (auto json = req->getJsonObject(); json && json->isMember("id")) {
            id = (*json)["id"].asInt();
        }
        else if (!req->getParameter("id").empty()) {
            id = std::stoi(req->getParameter("id"));
        }

        if (id <= 0) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            callback(resp);
            return;
        }

        auto client = drogon::app().getDbClient();
        auto res = client->execSqlSync("DELETE FROM events WHERE id = $1", id);
        if (res.affectedRows() == 0) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            callback(resp);
            return;
        }

        std::string place = "event" + std::to_string(id);
        client->execSqlSync("DELETE FROM polls WHERE place = $1", place);
        client->execSqlSync("DELETE FROM comment_boxes WHERE place = $1", place);

        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k200OK);
        callback(resp);
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in deleteEvent: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in deleteEvent: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}