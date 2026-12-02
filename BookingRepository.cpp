#include "BookingRepository.h"
#include <drogon/drogon.h>
#include <iomanip>
#include <sstream>

namespace {
    std::string tmToPgTimestamp(const std::tm& t) {
        std::ostringstream oss;
        oss << std::put_time(&t, "%Y-%m-%d %H:%M:%S");
        return oss.str();
    }

    std::tm pgTimestampToTm(const std::string& s) {
        std::tm t{};
        std::istringstream iss(s);
        iss >> std::get_time(&t, "%Y-%m-%d %H:%M:%S");
        return t;
    }

    Booking rowToBooking(const drogon::orm::Row& row) {
        return Booking(
            row["id"].as<int>(),
            row["user_id"].as<std::string>(),
            row["user_number"].as<int64_t>(),
            pgTimestampToTm(row["start_time"].as<std::string>()),
            row["sum_users"].as<int>(),
            row["description"].isNull() ? "" : row["description"].as<std::string>(),
            static_cast<BookingStatus>(row["status"].as<int>())
        );
    }
}

std::vector<Booking> BookingRepository::SelectAllBooking() {
    auto client = drogon::app().getDbClient();
    auto res = client->execSqlSync(
        "SELECT id, user_id, user_number, to_char(start_time, 'YYYY-MM-DD HH24:MI:SS') AS start_time, "
        "       sum_users, description, status "
        "FROM bookings "
        "ORDER BY start_time DESC, id DESC"
    );

    std::vector<Booking> bookings;
    bookings.reserve(res.size());
    for (const auto& row : res) {
        bookings.push_back(rowToBooking(row));
    }
    return bookings;
}

std::optional<Booking> BookingRepository::SelectBookingByUserId(const std::string& userId) {
    auto client = drogon::app().getDbClient();
    auto res = client->execSqlSync(
        "SELECT id, user_id, user_number, to_char(start_time, 'YYYY-MM-DD HH24:MI:SS') AS start_time, "
        "       sum_users, description, status "
        "FROM bookings "
        "WHERE user_id = $1 "
        "ORDER BY created_at DESC, id DESC "
        "LIMIT 1",
        userId
    );

    if (res.empty()) {
        return std::nullopt;
    }
    return rowToBooking(res[0]);
}

std::optional<Booking> BookingRepository::SelectBookingByUserNumber(int64_t userNumber) {
    auto client = drogon::app().getDbClient();
    auto res = client->execSqlSync(
        "SELECT id, user_id, user_number, to_char(start_time, 'YYYY-MM-DD HH24:MI:SS') AS start_time, "
        "       sum_users, description, status "
        "FROM bookings "
        "WHERE user_number = $1 "
        "ORDER BY created_at DESC, id DESC "
        "LIMIT 1",
        userNumber
    );

    if (res.empty()) {
        return std::nullopt;
    }
    return rowToBooking(res[0]);
}

bool BookingRepository::InsertBooking(const Booking& booking) {
    auto client = drogon::app().getDbClient();
    auto res = client->execSqlSync(
        "INSERT INTO bookings (user_id, user_number, start_time, sum_users, description, status) "
        "VALUES ($1, $2, $3::timestamp, $4, $5, $6)",
        booking.userId,
        booking.userNumber,
        tmToPgTimestamp(booking.startTime),
        booking.sumUsers,
        booking.description,
        static_cast<int>(booking.status)
    );
    return res.affectedRows() > 0;
}

bool BookingRepository::DeleteBooking(int id) {
    auto client = drogon::app().getDbClient();
    auto res = client->execSqlSync("DELETE FROM bookings WHERE id = $1", id);
    return res.affectedRows() > 0;
}

bool BookingRepository::UpdateBooking(const Booking& booking) {
    auto client = drogon::app().getDbClient();
    auto res = client->execSqlSync(
        "UPDATE bookings "
        "SET user_id = $1, user_number = $2, start_time = $3::timestamp, "
        "    sum_users = $4, description = $5, status = $6 "
        "WHERE id = $7",
        booking.userId,
        booking.userNumber,
        tmToPgTimestamp(booking.startTime),
        booking.sumUsers,
        booking.description,
        static_cast<int>(booking.status),
        booking.id
    );
    return res.affectedRows() > 0;
}