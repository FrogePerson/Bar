#pragma once
#include <drogon/HttpController.h>

class MainPhotoController : public drogon::HttpController<MainPhotoController> {
public:
    METHOD_LIST_BEGIN
        ADD_METHOD_TO(MainPhotoController::getMainPhoto, "/api/mainPhoto", drogon::Get);

    ADD_METHOD_TO(MainPhotoController::getMainPhoto, "/api/admin/mainPhoto", drogon::Get);
    ADD_METHOD_TO(MainPhotoController::updateMainPhoto, "/api/admin/mainPhoto", drogon::Post);
    ADD_METHOD_TO(MainPhotoController::deleteMainPhoto, "/api/admin/mainPhoto", drogon::Delete);
    METHOD_LIST_END

        void getMainPhoto(const drogon::HttpRequestPtr& req,
            std::function<void(const drogon::HttpResponsePtr&)>&& callback);

    void updateMainPhoto(const drogon::HttpRequestPtr& req,
        std::function<void(const drogon::HttpResponsePtr&)>&& callback);

    void deleteMainPhoto(const drogon::HttpRequestPtr& req,
        std::function<void(const drogon::HttpResponsePtr&)>&& callback);
};