#include <optional>
#include <drogon/utils/Utilities.h>
#include "PollController.h"
#include "PollRepository.h"


void PollController::getPoll(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback)
{
    try {
        std::string place = req->getParameter("place");
        if (place.empty()) {
            place = "main01";
        }

        std::string voterId = req->getCookie("bar_voter_id");
        auto poll = PollRepository::GetActivePollByPlace(place, voterId);

        if (!poll.has_value()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            callback(resp);
            return;
        }

        callback(drogon::HttpResponse::newHttpJsonResponse(poll->toJson()));
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in getPoll: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (...) {
        LOG_ERROR << "Unknown error in getPoll";
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void PollController::vote(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    auto json = req->getJsonObject();
    if (!json || !json->isMember("optionId") || !(*json)["optionId"].isInt()) {
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k400BadRequest);
        callback(resp);
        return;
    }

    int optionId = (*json)["optionId"].asInt();
    std::string place = (json->isMember("place") && (*json)["place"].isString())
        ? (*json)["place"].asString()
        : "main01";

    std::string voterId = req->getCookie("bar_voter_id");
    bool needNewCookie = false;

    if (voterId.empty() || voterId.size() > 64) {
        voterId = drogon::utils::getUuid();
        needNewCookie = true;
    }

    if (!PollRepository::Vote(optionId, voterId)) {
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k404NotFound);
        callback(resp);
        return;
    }

    auto updatedPoll = PollRepository::GetActivePollByPlace(place, voterId);
    drogon::HttpResponsePtr resp;

    if (updatedPoll.has_value()) {
        resp = drogon::HttpResponse::newHttpJsonResponse(updatedPoll->toJson());
    }
    else {
        Json::Value okJson;
        okJson["status"] = "ok";
        resp = drogon::HttpResponse::newHttpJsonResponse(okJson);
    }

    if (needNewCookie) {
        drogon::Cookie cookie("bar_voter_id", voterId);
        cookie.setPath("/");
        cookie.setMaxAge(60 * 60 * 24 * 365); // 1 год
        cookie.setHttpOnly(true);
        cookie.setSameSite(drogon::Cookie::SameSite::kLax);
        //cookie.setSecure(true); // Для локального тестирования по http:// закомментируй эту строку
        resp->addCookie(cookie);
    }

    callback(resp);
}


namespace {
    std::string trimPollStr(const std::string& s) {
        const auto start = s.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) return "";
        const auto end = s.find_last_not_of(" \t\r\n");
        return s.substr(start, end - start + 1);
    }

    bool isMainPlace(const std::string& place) {
        return place.rfind("main", 0) == 0;
    }

    bool parseOptionsFromJson(const Json::Value& json, std::vector<PollOption>& outOptions) {
        if (!json.isMember("options") || !json["options"].isArray()) {
            return false;
        }

        outOptions.clear();
        for (const auto& item : json["options"]) {
            int optId = 0;
            std::string text;

            if (item.isString()) {
                text = trimPollStr(item.asString());
            }
            else if (item.isObject() && item.isMember("text") && item["text"].isString()) {
                if (item.isMember("id") && item["id"].isInt()) {
                    optId = item["id"].asInt();
                }
                text = trimPollStr(item["text"].asString());
            }
            else {
                continue;
            }

            if (!text.empty() && text.size() <= 255) {
                outOptions.emplace_back(optId, std::move(text), 0, false);
            }
        }

        return outOptions.size() >= 2;
    }
} // namespace

void PollController::getAllpolls(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        auto polls = PollRepository::SelectAllPolls();
        Json::Value arr(Json::arrayValue);
        for (const auto& p : polls) {
            arr.append(p.toJson());
        }
        callback(drogon::HttpResponse::newHttpJsonResponse(arr));
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in getAllpolls: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in getAllpolls: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void PollController::addPoll(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        auto json = req->getJsonObject();
        if (!json || !json->isMember("question") || !(*json)["question"].isString()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Не указан вопрос голосования");
            callback(resp);
            return;
        }

        std::string question = trimPollStr((*json)["question"].asString());
        if (question.empty()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Вопрос не может быть пустым");
            callback(resp);
            return;
        }

        std::string place = (json->isMember("place") && (*json)["place"].isString())
            ? trimPollStr((*json)["place"].asString())
            : "main01";
        if (place.empty()) {
            place = "main01";
        }

        // Из этой панели разрешено создавать голосования только для главной страницы
        if (!isMainPlace(place)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Создание голосований в этой панели доступно только для главной страницы (main...)");
            callback(resp);
            return;
        }

        bool isActive = (json->isMember("isActive") && (*json)["isActive"].isBool())
            ? (*json)["isActive"].asBool()
            : true;

        std::vector<PollOption> options;
        if (!parseOptionsFromJson(*json, options)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Нужно минимум 2 варианта ответа");
            callback(resp);
            return;
        }

        // При создании id всех вариантов обнуляем (на случай вызова "Добавить как новое")
        for (auto& opt : options) {
            opt.id = 0;
        }

        Poll newPoll(0, std::move(question), std::move(place), isActive, 0, std::move(options));
        if (!PollRepository::AddPoll(newPoll)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k500InternalServerError);
            callback(resp);
            return;
        }

        auto resp = drogon::HttpResponse::newHttpJsonResponse(newPoll.toJson());
        resp->setStatusCode(drogon::k201Created);
        callback(resp);
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in addPoll: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in addPoll: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void PollController::updatePoll(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        auto json = req->getJsonObject();
        if (!json ||
            !json->isMember("id") || !(*json)["id"].isInt() ||
            !json->isMember("question") || !(*json)["question"].isString()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Некорректные данные голосования");
            callback(resp);
            return;
        }

        int id = (*json)["id"].asInt();
        std::string question = trimPollStr((*json)["question"].asString());
        if (id <= 0 || question.empty()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Вопрос и ID обязательны");
            callback(resp);
            return;
        }

        bool isActive = (json->isMember("isActive") && (*json)["isActive"].isBool())
            ? (*json)["isActive"].asBool()
            : true;

        std::vector<PollOption> options;
        if (!parseOptionsFromJson(*json, options)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Нужно минимум 2 варианта ответа");
            callback(resp);
            return;
        }

        // Проверяем текущий place в БД: для main-опросов можно менять слот main..., для событий place фиксирован
        std::string placeToSave;
        bool found = false;
        for (const auto& p : PollRepository::SelectAllPolls()) {
            if (p.id == id) {
                found = true;
                if (isMainPlace(p.place) && json->isMember("place") && (*json)["place"].isString()) {
                    std::string reqPlace = trimPollStr((*json)["place"].asString());
                    if (isMainPlace(reqPlace)) {
                        placeToSave = reqPlace;
                    }
                }
                break;
            }
        }

        if (!found) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            resp->setBody("Голосование не найдено");
            callback(resp);
            return;
        }

        Poll updatedPoll(id, std::move(question), std::move(placeToSave), isActive, 0, std::move(options));
        if (!PollRepository::UpdatePoll(updatedPoll)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k500InternalServerError);
            callback(resp);
            return;
        }

        callback(drogon::HttpResponse::newHttpJsonResponse(updatedPoll.toJson()));
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in updatePoll: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in updatePoll: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void PollController::deletePoll(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        int id = 0;
        auto json = req->getJsonObject();
        if (json && json->isMember("id") && (*json)["id"].isInt()) {
            id = (*json)["id"].asInt();
        }
        else {
            std::string idParam = req->getParameter("id");
            if (!idParam.empty()) {
                id = std::stoi(idParam);
            }
        }

        if (id <= 0) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Некорректный id голосования");
            callback(resp);
            return;
        }

        Poll target(id, "", "", false);
        if (!PollRepository::DeletePoll(target)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            resp->setBody("Голосование не найдено");
            callback(resp);
            return;
        }

        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k200OK);
        resp->setBody("Голосование удалено");
        callback(resp);
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in deletePoll: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in deletePoll: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}
