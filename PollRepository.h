#pragma once
#include <vector>
#include <optional>
#include <drogon/drogon.h>
#include "Poll.h"

class PollRepository {
public:
	static std::optional<Poll> GetActivePollByPlace(const std::string& place, const std::string& voterId);
	static bool Vote(int optionId, const std::string& voterId);

	static std::vector<Poll> GetActivePollsByPlace(const std::string& place, const std::string& voterId);
	static std::optional<Poll> GetPollByOptionId(int optionId, const std::string& voterId);

	static std::vector<Poll> SelectAllPolls();
	static bool AddPoll(Poll& poll);
	static bool UpdatePoll(Poll& poll);
	static bool DeletePoll(Poll& poll);
};