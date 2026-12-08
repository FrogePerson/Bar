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

namespace {
    std::string trimAdminCommentStr(const std::string& s) {
        const auto start = s.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) return "";
        const auto end = s.find_last_not_of(" \t\r\n");
        return s.substr(start, end - start + 1);
    }

    bool isMainCommentPlace(const std::string& place) {
        return place.rfind("main", 0) == 0;
    }

    int extractIdFromReq(const drogon::HttpRequestPtr& req) {
        auto json = req->getJsonObject();
        if (json && json->isMember("id") && (*json)["id"].isInt()) {
            return (*json)["id"].asInt();
        }
        std::string idParam = req->getParameter("id");
        if (!idParam.empty()) {
            return std::stoi(idParam);
        }
        return 0;
    }
} // namespace

void CommentController::getAllCommentBoxes(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        auto boxes = CommentRepository::SelectAllCommentBoxes();
        Json::Value arr(Json::arrayValue);
        for (const auto& box : boxes) {
            arr.append(box.toJson());
        }
        callback(drogon::HttpResponse::newHttpJsonResponse(arr));
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in getAllCommentBoxes: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in getAllCommentBoxes: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void CommentController::addCommentBox(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        auto json = req->getJsonObject();
        if (!json || !json->isMember("name") || !(*json)["name"].isString()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Не указано название блока комментариев");
            callback(resp);
            return;
        }

        std::string name = trimAdminCommentStr((*json)["name"].asString());
        if (name.empty() || name.size() > 255) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Название должно быть от 1 до 255 символов");
            callback(resp);
            return;
        }

        std::string place = (json->isMember("place") && (*json)["place"].isString())
            ? trimAdminCommentStr((*json)["place"].asString())
            : "main01";
        if (place.empty()) {
            place = "main01";
        }

        if (!isMainCommentPlace(place)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Создание блоков в этой панели доступно только для главной страницы (main...)");
            callback(resp);
            return;
        }

        bool isActive = (json->isMember("isActive") && (*json)["isActive"].isBool())
            ? (*json)["isActive"].asBool()
            : true;

        CommentBox newBox(0, std::move(name), {}, std::move(place), isActive);
        if (!CommentRepository::AddCommentBox(newBox)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k500InternalServerError);
            callback(resp);
            return;
        }

        auto resp = drogon::HttpResponse::newHttpJsonResponse(newBox.toJson());
        resp->setStatusCode(drogon::k201Created);
        callback(resp);
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in addCommentBox: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in addCommentBox: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void CommentController::updateCommentBox(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        auto json = req->getJsonObject();
        if (!json ||
            !json->isMember("id") || !(*json)["id"].isInt() ||
            !json->isMember("name") || !(*json)["name"].isString()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Некорректные данные блока комментариев");
            callback(resp);
            return;
        }

        int id = (*json)["id"].asInt();
        std::string name = trimAdminCommentStr((*json)["name"].asString());
        if (id <= 0 || name.empty() || name.size() > 255) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("ID и корректное название обязательны");
            callback(resp);
            return;
        }

        bool isActive = (json->isMember("isActive") && (*json)["isActive"].isBool())
            ? (*json)["isActive"].asBool()
            : true;

        std::string placeToSave;
        bool found = false;
        for (const auto& box : CommentRepository::SelectAllCommentBoxes()) {
            if (box.id == id) {
                found = true;
                if (isMainCommentPlace(box.place) && json->isMember("place") && (*json)["place"].isString()) {
                    std::string reqPlace = trimAdminCommentStr((*json)["place"].asString());
                    if (isMainCommentPlace(reqPlace)) {
                        placeToSave = reqPlace;
                    }
                }
                break;
            }
        }

        if (!found) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            resp->setBody("Блок комментариев не найден");
            callback(resp);
            return;
        }

        CommentBox updatedBox(id, std::move(name), {}, std::move(placeToSave), isActive);
        if (!CommentRepository::UpdateCommentBox(updatedBox)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k500InternalServerError);
            callback(resp);
            return;
        }

        callback(drogon::HttpResponse::newHttpJsonResponse(updatedBox.toJson()));
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in updateCommentBox: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in updateCommentBox: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void CommentController::deleteCommentBox(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        int id = extractIdFromReq(req);
        if (id <= 0) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Некорректный id блока");
            callback(resp);
            return;
        }

        if (!CommentRepository::DeleteCommentBox(id)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            resp->setBody("Блок комментариев не найден");
            callback(resp);
            return;
        }

        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k200OK);
        resp->setBody("Блок комментариев удалён");
        callback(resp);
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in deleteCommentBox: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in deleteCommentBox: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void CommentController::deleteComment(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        int id = extractIdFromReq(req);
        if (id <= 0) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Некорректный id комментария");
            callback(resp);
            return;
        }

        if (!CommentRepository::DeleteComment(id)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            resp->setBody("Комментарий не найден");
            callback(resp);
            return;
        }

        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k200OK);
        resp->setBody("Комментарий удалён");
        callback(resp);
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in deleteComment: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in deleteComment: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}