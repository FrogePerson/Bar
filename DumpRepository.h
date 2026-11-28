#pragma once
#include <drogon/drogon.h>
#include "Dump.h"
#include <vector>
#include <optional>

class DumpRepository {
public:
	static std::vector<Dump> selectAllDumps();
	static void addDump(Dump dump);
	static void deleteDump(Dump dump);
	static void updateDump(Dump dump);
};