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
