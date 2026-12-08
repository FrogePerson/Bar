#pragma once
#include <drogon/HttpController.h>

class GalleryController : public drogon::HttpController<GalleryController> {
public:
    METHOD_LIST_BEGIN
        ADD_METHOD_TO(GalleryController::getGallery, "/api/gallery", drogon::Get);

    ADD_METHOD_TO(GalleryController::getGallery, "/api/admin/gallery", drogon::Get);
    ADD_METHOD_TO(GalleryController::addSection, "/api/admin/gallery", drogon::Post);
    ADD_METHOD_TO(GalleryController::updateSection, "/api/admin/gallery", drogon::Put);
    ADD_METHOD_TO(GalleryController::deleteSection, "/api/admin/gallery", drogon::Delete);

    ADD_METHOD_TO(GalleryController::addImage, "/api/admin/gallery/image", drogon::Post);
    ADD_METHOD_TO(GalleryController::updateImage, "/api/admin/gallery/image/update", drogon::Post);
    ADD_METHOD_TO(GalleryController::deleteImage, "/api/admin/gallery/image", drogon::Delete);
    METHOD_LIST_END

        void getGallery(const drogon::HttpRequestPtr& req,
            std::function<void(const drogon::HttpResponsePtr&)>&& callback);

    void addSection(const drogon::HttpRequestPtr& req,
        std::function<void(const drogon::HttpResponsePtr&)>&& callback);

    void updateSection(const drogon::HttpRequestPtr& req,
        std::function<void(const drogon::HttpResponsePtr&)>&& callback);

    void deleteSection(const drogon::HttpRequestPtr& req,
        std::function<void(const drogon::HttpResponsePtr&)>&& callback);

    void addImage(const drogon::HttpRequestPtr& req,
        std::function<void(const drogon::HttpResponsePtr&)>&& callback);

    void updateImage(const drogon::HttpRequestPtr& req,
        std::function<void(const drogon::HttpResponsePtr&)>&& callback);

    void deleteImage(const drogon::HttpRequestPtr& req,
        std::function<void(const drogon::HttpResponsePtr&)>&& callback);
};