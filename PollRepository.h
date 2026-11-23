#pragma once
#include <vector>
#include <optional>
#include <drogon/drogon.h>
#include "Poll.h"

class PollRepository {
public:
	static std::optional<Poll> GetActivePollByPlace(const std::string& place, const std::string& voterId);

	static bool Vote(int optionId, const std::string& voterId);
};