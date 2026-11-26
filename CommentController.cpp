#include "CommentController.h"
#include "CommentRepository.h"
#include <drogon/utils/Utilities.h>

namespace {
    std::string trimString(const std::string& s) {
        const auto start = s.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) return "";
        const auto end = s.find_last_not_of(" \t\r\n");
        return s.substr(start, end - start + 1);
    }
}

void CommentController::getCommentBoxByPlace(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        std::string place = req->getParameter("place");
        if (place.empty()) {
            place = "main01";
        }

        auto box = CommentRepository::SelectCommentBoxByPlace(place);
        if (!box.has_value()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            callback(resp);
            return;
        }

        Json::Value result = box->toJson();

        std::string commentatorId = req->getCookie("bar_voter_id");
        if (!commentatorId.empty() && commentatorId.size() <= 64) {
            result["savedName"] = CommentRepository::GetLastNameByCommentatorId(commentatorId);
        }
        else {
            result["savedName"] = "";
        }

        callback(drogon::HttpResponse::newHttpJsonResponse(result));
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in getCommentBoxByPlace: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in getCommentBoxByPlace: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void CommentController::comment(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        auto json = req->getJsonObject();
        if (!json ||
            !json->isMember("boxId") || !(*json)["boxId"].isInt() ||
            !json->isMember("name") || !(*json)["name"].isString() ||
            !json->isMember("txt") || !(*json)["txt"].isString()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            callback(resp);
            return;
        }

        int boxId = (*json)["boxId"].asInt();
        std::string name = trimString((*json)["name"].asString());
        std::string txt = trimString((*json)["txt"].asString());
        std::string place = (json->isMember("place") && (*json)["place"].isString())
            ? (*json)["place"].asString()
            : "main01";

        if (name.empty() || name.size() > 100 || txt.empty() || txt.size() > 1000) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            callback(resp);
            return;
        }

        std::string commentatorId = req->getCookie("bar_voter_id");
        bool needNewCookie = false;

        if (commentatorId.empty() || commentatorId.size() > 64) {
            commentatorId = drogon::utils::getUuid();
            needNewCookie = true;
        }

        if (!CommentRepository::InsertCommentInBox(boxId, name, txt, commentatorId)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            callback(resp);
            return;
        }

        auto updatedBox = CommentRepository::SelectCommentBoxByPlace(place);
        drogon::HttpResponsePtr resp;

        if (updatedBox.has_value()) {
            Json::Value result = updatedBox->toJson();
            result["savedName"] = name;
            resp = drogon::HttpResponse::newHttpJsonResponse(result);
        }
        else {
            Json::Value okJson;
            okJson["status"] = "ok";
            resp = drogon::HttpResponse::newHttpJsonResponse(okJson);
        }

        if (needNewCookie) {
            drogon::Cookie cookie("bar_voter_id", commentatorId);
            cookie.setPath("/");
            cookie.setMaxAge(60 * 60 * 24 * 365); // 1 год
            cookie.setHttpOnly(true);
            cookie.setSameSite(drogon::Cookie::SameSite::kLax);
            //cookie.setSecure(true); // Для локального http:// без SSL закомментируй эту строку
            resp->addCookie(cookie);
        }

        callback(resp);
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in comment: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in comment: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}