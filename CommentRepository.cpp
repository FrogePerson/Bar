#include "CommentRepository.h"
#include <drogon/drogon.h>
#include <unordered_map>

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

std::vector<CommentBox> CommentRepository::SelectAllCommentBoxes() {
    auto client = drogon::app().getDbClient();

    auto boxesRes = client->execSqlSync(
        "SELECT id, name, place, is_active "
        "FROM comment_boxes "
        "ORDER BY created_at DESC, id DESC"
    );

    std::vector<CommentBox> boxes;
    boxes.reserve(boxesRes.size());

    std::unordered_map<int, size_t> idToIndex;
    for (const auto& row : boxesRes) {
        int id = row["id"].as<int>();
        idToIndex[id] = boxes.size();

        boxes.emplace_back(
            id,
            row["name"].as<std::string>(),
            std::vector<Comment>{},
            row["place"].isNull() ? "main01" : row["place"].as<std::string>(),
            row["is_active"].as<bool>()
        );
    }

    if (boxes.empty()) {
        return boxes;
    }

    auto commentsRes = client->execSqlSync(
        "SELECT id, box_id, name, txt, commentator_id "
        "FROM comments "
        "ORDER BY created_at DESC, id DESC"
    );

    for (const auto& row : commentsRes) {
        int boxId = row["box_id"].as<int>();
        auto it = idToIndex.find(boxId);
        if (it == idToIndex.end()) continue;

        boxes[it->second].comments.emplace_back(
            row["id"].as<int>(),
            row["name"].as<std::string>(),
            row["txt"].as<std::string>(),
            row["commentator_id"].as<std::string>()
        );
    }

    return boxes;
}

bool CommentRepository::AddCommentBox(CommentBox& box) {
    auto client = drogon::app().getDbClient();

    auto res = client->execSqlSync(
        "INSERT INTO comment_boxes (name, place, is_active) "
        "VALUES ($1, $2, $3) "
        "RETURNING id",
        box.name, box.place, box.isActive
    );

    if (res.empty()) {
        return false;
    }

    box.id = res[0]["id"].as<int>();
    return true;
}

bool CommentRepository::UpdateCommentBox(CommentBox& box) {
    auto client = drogon::app().getDbClient();

    // Поле place не перезаписываем, если пришла пустая строка (блоки событий сохраняют привязку)
    auto res = client->execSqlSync(
        "UPDATE comment_boxes "
        "SET name = $1, "
        "    is_active = $2, "
        "    place = CASE WHEN $3 <> '' THEN $3 ELSE place END "
        "WHERE id = $4",
        box.name, box.isActive, box.place, box.id
    );

    return res.affectedRows() > 0;
}

bool CommentRepository::DeleteCommentBox(int id) {
    auto client = drogon::app().getDbClient();
    auto res = client->execSqlSync("DELETE FROM comment_boxes WHERE id = $1", id);
    return res.affectedRows() > 0;
}

bool CommentRepository::DeleteComment(int commentId) {
    auto client = drogon::app().getDbClient();
    auto res = client->execSqlSync("DELETE FROM comments WHERE id = $1", commentId);
    return res.affectedRows() > 0;
}