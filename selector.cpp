#include "selector.h"

#include <stdexcept>

DateSelector::DateSelector(Date from, Date to) : from_(from), to_(to) {
    if (to < from) {
        throw std::invalid_argument("Invalid date interval");
    }
}

bool DateSelector::matches(const Event& event) const {
    return !(event.date() < from_) && event.date() < to_;
}

bool AllSelector::matches(const Event&) const {
    return true;
}
