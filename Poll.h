#pragma once
#include <string>
#include <vector>
#include <utility>
#include <json/json.h>

struct PollOption {
    int id;
    std::string text;
    int votes;
    bool votedByMe;

    PollOption(int id, std::string text, int votes, bool votedByMe)
        : id(id), text(std::move(text)), votes(votes), votedByMe(votedByMe) {
    }

    Json::Value toJson() const {
        Json::Value ret;
        ret["id"] = id;
        ret["text"] = text;
        ret["votes"] = votes;
        ret["votedByMe"] = votedByMe;
        return ret;
    }
};

struct Poll {
    int id;
    std::string question;
    std::string place;
    bool isActive;
    int totalVotes;
    std::vector<PollOption> options;

    Poll(int id,
        std::string question,
        std::string place,
        bool isActive,
        int totalVotes = 0,
        std::vector<PollOption> options = {})
        : id(id),
        question(std::move(question)),
        place(std::move(place)),
        isActive(isActive),
        totalVotes(totalVotes),
        options(std::move(options)) {
    }

    Json::Value toJson() const {
        Json::Value ret;
        ret["id"] = id;
        ret["question"] = question;
        ret["place"] = place;
        ret["isActive"] = isActive;
        ret["totalVotes"] = totalVotes;

        Json::Value optsJson(Json::arrayValue);
        for (const auto& opt : options) {
            optsJson.append(opt.toJson());
        }
        ret["options"] = optsJson;

        return ret;
    }
};