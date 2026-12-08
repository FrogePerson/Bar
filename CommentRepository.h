#pragma once
#include "Comment.h"
#include <optional>
#include <string>
#include <vector>

class CommentRepository {
public:
    static std::optional<CommentBox> SelectCommentBoxByPlace(const std::string& place);
    static bool InsertCommentInBox(int boxId,
        const std::string& name,
        const std::string& txt,
        const std::string& commentatorId);
    static std::string GetLastNameByCommentatorId(const std::string& commentatorId);

    static std::vector<CommentBox> SelectAllCommentBoxes();
    static bool AddCommentBox(CommentBox& box);
    static bool UpdateCommentBox(CommentBox& box);
    static bool DeleteCommentBox(int id);
    static bool DeleteComment(int commentId);
};