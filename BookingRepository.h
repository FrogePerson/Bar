#pragma once
#include "Booking.h"
#include <optional>
#include <string>
#include <vector>

class BookingRepository {
public:
    static std::vector<Booking> SelectAllBooking();
    static std::optional<Booking> SelectBookingByUserId(const std::string& userId);
    static std::optional<Booking> SelectBookingByUserNumber(int64_t userNumber);
    static bool InsertBooking(const Booking& booking);
    static bool DeleteBooking(int id);
    static bool UpdateBooking(const Booking& booking);
};