#pragma once

#include <iosfwd>
#include <string>

class Date {
public:
    Date(int year, int month, int day);

    int year() const noexcept;
    int month() const noexcept;
    int day() const noexcept;

    bool operator<(const Date& other) const noexcept;
    bool operator==(const Date& other) const noexcept = default;

private:
    int year_;
    int month_;
    int day_;
};

class Event {
public:
    Event(std::string name, Date date);
    explicit Event(Date date);
    Event(const Event& other);
    Event(Event&& other) noexcept;
    Event& operator=(const Event&) = default;
    Event& operator=(Event&&) noexcept = default;
    ~Event();

    const std::string& name() const noexcept;
    const Date& date() const noexcept;
    bool operator<(const Event& other) const noexcept;
    bool operator==(const Event& other) const noexcept;

    static int liveCount() noexcept;

private:
    std::string name_;
    Date date_;
    static int liveCount_;
};

std::ostream& operator<<(std::ostream& out, const Event& event);
