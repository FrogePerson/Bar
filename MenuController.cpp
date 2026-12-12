#include "MenuController.h"

void MenuController::getDishes(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        std::string category = req->getParameter("category");
        if (category.empty()) category = "top";

        auto dishes = MenuService::GetInstance().GetDishes(category);

        Json::Value jsonArray(Json::arrayValue);
        for (const auto& dish : dishes) {
            jsonArray.append(dish.toJson());
        }

        auto resp = drogon::HttpResponse::newHttpJsonResponse(jsonArray);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in getDishes: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void MenuController::like(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        auto json = req->getJsonObject();
        if (!json || !json->isMember("id") || !(*json)["id"].isInt()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            callback(resp);
            return;
        }

        int id = (*json)["id"].asInt();
        int delta = (json->isMember("delta") && (*json)["delta"].isInt() && (*json)["delta"].asInt() < 0)
            ? -1
            : 1;

        if (id <= 0 || !DishRepository::like(id, delta)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            callback(resp);
            return;
        }

        Json::Value ret;
        ret["status"] = "ok";
        callback(drogon::HttpResponse::newHttpJsonResponse(ret));
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in like: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in like: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}