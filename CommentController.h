#pragma once
#include <drogon/HttpController.h>

class CommentController : public drogon::HttpController<CommentController> {
public:
    METHOD_LIST_BEGIN
        ADD_METHOD_TO(CommentController::getCommentBoxByPlace, "/api/comments", drogon::Get);
    ADD_METHOD_TO(CommentController::comment, "/api/comment", drogon::Post);

    ADD_METHOD_TO(CommentController::getAllCommentBoxes, "/api/admin/comments", drogon::Get);
    ADD_METHOD_TO(CommentController::addCommentBox, "/api/admin/comments", drogon::Post);
    ADD_METHOD_TO(CommentController::updateCommentBox, "/api/admin/comments", drogon::Put);
    ADD_METHOD_TO(CommentController::deleteCommentBox, "/api/admin/comments", drogon::Delete);
    ADD_METHOD_TO(CommentController::deleteComment, "/api/admin/comment", drogon::Delete);
    METHOD_LIST_END

        void getCommentBoxByPlace(const drogon::HttpRequestPtr& req,
            std::function<void(const drogon::HttpResponsePtr&)>&& callback);

    void comment(const drogon::HttpRequestPtr& req,
        std::function<void(const drogon::HttpResponsePtr&)>&& callback);

    void getAllCommentBoxes(const drogon::HttpRequestPtr& req,
        std::function<void(const drogon::HttpResponsePtr&)>&& callback);

    void addCommentBox(const drogon::HttpRequestPtr& req,
        std::function<void(const drogon::HttpResponsePtr&)>&& callback);

    void updateCommentBox(const drogon::HttpRequestPtr& req,
        std::function<void(const drogon::HttpResponsePtr&)>&& callback);

    void deleteCommentBox(const drogon::HttpRequestPtr& req,
        std::function<void(const drogon::HttpResponsePtr&)>&& callback);

    void deleteComment(const drogon::HttpRequestPtr& req,
        std::function<void(const drogon::HttpResponsePtr&)>&& callback);
};