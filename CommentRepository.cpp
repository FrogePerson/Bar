#include "CommentRepository.h"
#include <drogon/drogon.h>

std::optional<CommentBox> CommentRepository::SelectCommentBoxByPlace(const std::string& place) {
    auto client = drogon::app().getDbClient();

    auto boxRes = client->execSqlSync(
        "SELECT id, name, place "
        "FROM comment_boxes "
        "WHERE place = $1 AND is_active = true "
        "ORDER BY created_at DESC "
        "LIMIT 1",
        place
    );

    if (boxRes.empty()) {
        return std::nullopt;
    }

    int boxId = boxRes[0]["id"].as<int>();
    std::string boxName = boxRes[0]["name"].as<std::string>();
    std::string boxPlace = boxRes[0]["place"].as<std::string>();

    auto commentsRes = client->execSqlSync(
        "SELECT id, name, txt, commentator_id "
        "FROM comments "
        "WHERE box_id = $1 "
        "ORDER BY created_at DESC "
        "LIMIT 100",
        boxId
    );

    std::vector<Comment> comments;
    comments.reserve(commentsRes.size());

    for (const auto& row : commentsRes) {
        comments.emplace_back(
            row["id"].as<int>(),
            row["name"].as<std::string>(),
            row["txt"].as<std::string>(),
            row["commentator_id"].as<std::string>()
        );
    }

    return CommentBox(boxId, std::move(boxName), std::move(comments), std::move(boxPlace));
}

bool CommentRepository::InsertCommentInBox(int boxId,
    const std::string& name,
    const std::string& txt,
    const std::string& commentatorId) {
    auto client = drogon::app().getDbClient();

    auto res = client->execSqlSync(
        "INSERT INTO comments (box_id, name, txt, commentator_id) "
        "SELECT id, $2, $3, $4 "
        "FROM comment_boxes "
        "WHERE id = $1 AND is_active = true",
        boxId, name, txt, commentatorId
    );

    return res.affectedRows() > 0;
}

std::string CommentRepository::GetLastNameByCommentatorId(const std::string& commentatorId) {
    if (commentatorId.empty()) {
        return "";
    }

    auto client = drogon::app().getDbClient();
    auto res = client->execSqlSync(
        "SELECT name "
        "FROM comments "
        "WHERE commentator_id = $1 "
        "ORDER BY created_at DESC "
        "LIMIT 1",
        commentatorId
    );

    if (res.empty()) {
        return "";
    }

    return res[0]["name"].as<std::string>();
}