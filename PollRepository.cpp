#include "PollRepository.h"

std::optional<Poll> PollRepository::GetActivePollByPlace(const std::string& place, const std::string& voterId) {
    auto client = drogon::app().getDbClient();

    auto pollRes = client->execSqlSync(
        "SELECT id, question, place, is_active "
        "FROM polls "
        "WHERE place = $1 AND is_active = true "
        "ORDER BY created_at DESC "
        "LIMIT 1",
        place
    );

    if (pollRes.empty()) {
        return std::nullopt;
    }

    int pollId = pollRes[0]["id"].as<int>();
    std::string question = pollRes[0]["question"].as<std::string>();
    std::string pollPlace = pollRes[0]["place"].as<std::string>();
    bool isActive = pollRes[0]["is_active"].as<bool>();

    auto optionsRes = client->execSqlSync(
        "SELECT o.id, o.text, "
        "       COUNT(v.id) AS votes_count, "
        "       COALESCE(BOOL_OR(v.voter_id = $1), false) AS voted_by_me "
        "FROM poll_options o "
        "LEFT JOIN poll_votes v ON v.option_id = o.id "
        "WHERE o.poll_id = $2 "
        "GROUP BY o.id, o.text "
        "ORDER BY o.id",
        voterId, pollId
    );

    std::vector<PollOption> options;
    options.reserve(optionsRes.size());
    int totalVotes = 0;

    for (const auto& oRow : optionsRes) {
        int count = oRow["votes_count"].as<int>();
        totalVotes += count;

        options.emplace_back(
            oRow["id"].as<int>(),
            oRow["text"].as<std::string>(),
            count,
            oRow["voted_by_me"].as<bool>()
        );
    }

    return Poll(pollId, std::move(question), std::move(pollPlace), isActive, totalVotes, std::move(options));
}

bool PollRepository::Vote(int optionId, const std::string& voterId)
{
    auto client = drogon::app().getDbClient();

    try {
        auto res = client->execSqlSync(
            "INSERT INTO poll_votes (poll_id, option_id, voter_id) "
            "SELECT o.poll_id, o.id, $2 "
            "FROM poll_options o "
            "JOIN polls p ON p.id = o.poll_id "
            "WHERE o.id = $1 AND p.is_active = true "
            "ON CONFLICT (poll_id, voter_id) "
            "DO UPDATE SET option_id = EXCLUDED.option_id",
            optionId, voterId
        );

        return res.affectedRows() > 0;
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in Vote: " << e.base().what();
        return false;
    }
}

std::vector<Poll> PollRepository::SelectAllPolls() {
    auto client = drogon::app().getDbClient();

    auto pollsRes = client->execSqlSync(
        "SELECT id, question, place, is_active "
        "FROM polls "
        "ORDER BY created_at DESC, id DESC"
    );

    std::vector<Poll> polls;
    polls.reserve(pollsRes.size());

    std::unordered_map<int, size_t> idToIndex;
    for (const auto& row : pollsRes) {
        int id = row["id"].as<int>();
        idToIndex[id] = polls.size();

        polls.emplace_back(
            id,
            row["question"].as<std::string>(),
            row["place"].isNull() ? "main01" : row["place"].as<std::string>(),
            row["is_active"].as<bool>(),
            0
        );
    }

    if (polls.empty()) {
        return polls;
    }

    auto optionsRes = client->execSqlSync(
        "SELECT o.id, o.poll_id, o.text, COUNT(v.id) AS votes_count "
        "FROM poll_options o "
        "LEFT JOIN poll_votes v ON v.option_id = o.id "
        "GROUP BY o.id, o.poll_id, o.text "
        "ORDER BY o.id ASC"
    );

    for (const auto& oRow : optionsRes) {
        int pollId = oRow["poll_id"].as<int>();
        auto it = idToIndex.find(pollId);
        if (it == idToIndex.end()) continue;

        int count = oRow["votes_count"].as<int>();
        polls[it->second].totalVotes += count;
        polls[it->second].options.emplace_back(
            oRow["id"].as<int>(),
            oRow["text"].as<std::string>(),
            count,
            false
        );
    }

    return polls;
}

bool PollRepository::AddPoll(Poll& poll) {
    auto client = drogon::app().getDbClient();
    auto trans = client->newTransaction();

    auto pollRes = trans->execSqlSync(
        "INSERT INTO polls (question, place, is_active) "
        "VALUES ($1, $2, $3) "
        "RETURNING id",
        poll.question, poll.place, poll.isActive
    );

    if (pollRes.empty()) {
        trans->rollback();
        return false;
    }

    poll.id = pollRes[0]["id"].as<int>();

    for (auto& opt : poll.options) {
        auto optRes = trans->execSqlSync(
            "INSERT INTO poll_options (poll_id, text) "
            "VALUES ($1, $2) "
            "RETURNING id",
            poll.id, opt.text
        );
        if (!optRes.empty()) {
            opt.id = optRes[0]["id"].as<int>();
        }
    }

    return true;
}

bool PollRepository::UpdatePoll(Poll& poll) {
    auto client = drogon::app().getDbClient();
    auto trans = client->newTransaction();

    // Поле place не перезаписываем, если пришла пустая строка (опросы событий сохраняют привязку к событию)
    auto updRes = trans->execSqlSync(
        "UPDATE polls "
        "SET question = $1, "
        "    is_active = $2, "
        "    place = CASE WHEN $3 <> '' THEN $3 ELSE place END "
        "WHERE id = $4",
        poll.question, poll.isActive, poll.place, poll.id
    );

    if (updRes.affectedRows() == 0) {
        trans->rollback();
        return false;
    }

    // Синхронизируем варианты ответа с сохранением голосов у оставшихся вариантов
    std::unordered_set<int> keepIds;
    for (const auto& opt : poll.options) {
        if (opt.id > 0) {
            keepIds.insert(opt.id);
        }
    }

    auto existingOpts = trans->execSqlSync(
        "SELECT id FROM poll_options WHERE poll_id = $1",
        poll.id
    );

    for (const auto& row : existingOpts) {
        int existingId = row["id"].as<int>();
        if (keepIds.find(existingId) == keepIds.end()) {
            trans->execSqlSync(
                "DELETE FROM poll_options WHERE id = $1 AND poll_id = $2",
                existingId, poll.id
            );
        }
    }

    for (auto& opt : poll.options) {
        if (opt.id > 0) {
            trans->execSqlSync(
                "UPDATE poll_options SET text = $1 WHERE id = $2 AND poll_id = $3",
                opt.text, opt.id, poll.id
            );
        }
        else {
            auto insRes = trans->execSqlSync(
                "INSERT INTO poll_options (poll_id, text) VALUES ($1, $2) RETURNING id",
                poll.id, opt.text
            );
            if (!insRes.empty()) {
                opt.id = insRes[0]["id"].as<int>();
            }
        }
    }

    return true;
}

bool PollRepository::DeletePoll(Poll& poll) {
    auto client = drogon::app().getDbClient();
    auto res = client->execSqlSync("DELETE FROM polls WHERE id = $1", poll.id);
    return res.affectedRows() > 0;
}

std::vector<Poll> PollRepository::GetActivePollsByPlace(const std::string& place, const std::string& voterId) {
    auto client = drogon::app().getDbClient();

    auto pollsRes = client->execSqlSync(
        "SELECT id, question, place, is_active "
        "FROM polls "
        "WHERE place = $1 AND is_active = true "
        "ORDER BY created_at ASC, id ASC",
        place
    );

    std::vector<Poll> polls;
    polls.reserve(pollsRes.size());

    std::unordered_map<int, size_t> idToIndex;
    for (const auto& row : pollsRes) {
        int id = row["id"].as<int>();
        idToIndex[id] = polls.size();

        polls.emplace_back(
            id,
            row["question"].as<std::string>(),
            row["place"].as<std::string>(),
            row["is_active"].as<bool>(),
            0
        );
    }

    if (polls.empty()) {
        return polls;
    }

    auto optionsRes = client->execSqlSync(
        "SELECT o.id, o.poll_id, o.text, "
        "       COUNT(v.id) AS votes_count, "
        "       COALESCE(BOOL_OR(v.voter_id = $1), false) AS voted_by_me "
        "FROM poll_options o "
        "JOIN polls p ON p.id = o.poll_id "
        "LEFT JOIN poll_votes v ON v.option_id = o.id "
        "WHERE p.place = $2 AND p.is_active = true "
        "GROUP BY o.id, o.poll_id, o.text "
        "ORDER BY o.id ASC",
        voterId, place
    );

    for (const auto& oRow : optionsRes) {
        int pollId = oRow["poll_id"].as<int>();
        auto it = idToIndex.find(pollId);
        if (it == idToIndex.end()) continue;

        int count = oRow["votes_count"].as<int>();
        polls[it->second].totalVotes += count;
        polls[it->second].options.emplace_back(
            oRow["id"].as<int>(),
            oRow["text"].as<std::string>(),
            count,
            oRow["voted_by_me"].as<bool>()
        );
    }

    return polls;
}

std::optional<Poll> PollRepository::GetPollByOptionId(int optionId, const std::string& voterId) {
    auto client = drogon::app().getDbClient();

    auto pollRes = client->execSqlSync(
        "SELECT p.id, p.question, p.place, p.is_active "
        "FROM polls p "
        "JOIN poll_options o ON o.poll_id = p.id "
        "WHERE o.id = $1 "
        "LIMIT 1",
        optionId
    );

    if (pollRes.empty()) {
        return std::nullopt;
    }

    int pollId = pollRes[0]["id"].as<int>();
    std::string question = pollRes[0]["question"].as<std::string>();
    std::string pollPlace = pollRes[0]["place"].as<std::string>();
    bool isActive = pollRes[0]["is_active"].as<bool>();

    auto optionsRes = client->execSqlSync(
        "SELECT o.id, o.text, "
        "       COUNT(v.id) AS votes_count, "
        "       COALESCE(BOOL_OR(v.voter_id = $1), false) AS voted_by_me "
        "FROM poll_options o "
        "LEFT JOIN poll_votes v ON v.option_id = o.id "
        "WHERE o.poll_id = $2 "
        "GROUP BY o.id, o.text "
        "ORDER BY o.id ASC",
        voterId, pollId
    );

    std::vector<PollOption> options;
    options.reserve(optionsRes.size());
    int totalVotes = 0;

    for (const auto& oRow : optionsRes) {
        int count = oRow["votes_count"].as<int>();
        totalVotes += count;
        options.emplace_back(
            oRow["id"].as<int>(),
            oRow["text"].as<std::string>(),
            count,
            oRow["voted_by_me"].as<bool>()
        );
    }

    return Poll(pollId, std::move(question), std::move(pollPlace), isActive, totalVotes, std::move(options));
}