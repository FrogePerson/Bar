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
