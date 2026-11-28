#include "DumpRepository.h"

std::vector<Dump> DumpRepository::selectAllDumps()
{
    auto client = drogon::app().getDbClient();
    auto res = client->execSqlSync(
        "SELECT id, name, status, date FROM dumps ORDER BY date DESC, id DESC"
    );

    std::vector<Dump> dumps;
    dumps.reserve(res.size());

    for (const auto& row : res) {
        dumps.emplace_back(
            row["id"].as<int>(),
            row["name"].as<std::string>(),
            row["status"].as<bool>(),
            row["date"].as<int>()
        );
    }

    return dumps;
}

void DumpRepository::addDump(Dump dump)
{
    auto client = drogon::app().getDbClient();
    client->execSqlSync(
        "INSERT INTO dumps (name, status, date) VALUES ($1, $2, $3)",
        dump.name, dump.status, dump.date
    );
}

void DumpRepository::deleteDump(Dump dump)
{
    auto client = drogon::app().getDbClient();
    if (dump.id > 0) {
        client->execSqlSync("DELETE FROM dumps WHERE id = $1", dump.id);
    }
    else {
        client->execSqlSync("DELETE FROM dumps WHERE name = $1", dump.name);
    }
}

void DumpRepository::updateDump(Dump dump)
{
    auto client = drogon::app().getDbClient();

    if (dump.status) {
        client->execSqlSync("UPDATE dumps SET status = false WHERE id != $1", dump.id);
    }

    client->execSqlSync(
        "UPDATE dumps SET name = $1, status = $2, date = $3 WHERE id = $4",
        dump.name, dump.status, dump.date, dump.id
    );
}
