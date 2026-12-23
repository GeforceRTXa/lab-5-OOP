#include "event.h"

#include <ostream>
#include <stdexcept>
#include <utility>

Date::Date(int year, int month, int day)
    : year_(year), month_(month), day_(day) {
    if (year < 1 || month < 1 || month > 12) {
        throw std::invalid_argument("Invalid year or month");
    }

    const int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = daysInMonth[month - 1];
    bool leapYear = year % 400 == 0 || (year % 4 == 0 && year % 100 != 0);
    if (month == 2 && leapYear) {
        ++maxDay;
    }
    if (day < 1 || day > maxDay) {
        throw std::invalid_argument("Invalid day");
    }
}

int Date::year() const noexcept { return year_; }
int Date::month() const noexcept { return month_; }
int Date::day() const noexcept { return day_; }

bool Date::operator<(const Date& other) const noexcept {
    if (year_ != other.year_) {
        return year_ < other.year_;
    }
    if (month_ != other.month_) {
        return month_ < other.month_;
    }
    return day_ < other.day_;
}

int Event::liveCount_ = 0;

Event::Event(std::string name, Date date)
    : name_(std::move(name)), date_(date) {
    ++liveCount_;
}

Event::Event(Date date) : Event("", date) {}

Event::Event(const Event& other)
    : Event(other.name_, other.date_) {}

Event::Event(Event&& other) noexcept
    : name_(std::move(other.name_)), date_(other.date_) {
    ++liveCount_;
}

Event::~Event() {
    --liveCount_;
}

const std::string& Event::name() const noexcept { return name_; }
const Date& Event::date() const noexcept { return date_; }

bool Event::operator<(const Event& other) const noexcept {
    return date_ < other.date_;
}

bool Event::operator==(const Event& other) const noexcept {
    return date_ == other.date_;
}

int Event::liveCount() noexcept {
    return liveCount_;
}

std::ostream& operator<<(std::ostream& out, const Event& event) {
    const Date& date = event.date();
    return out << event.name() << ' ' << date.year() << ' '
               << date.month() << ' ' << date.day();
}
