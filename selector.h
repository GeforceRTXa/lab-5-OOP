#pragma once

#include "event.h"

class Selector {
public:
    virtual ~Selector() = default;
    virtual bool matches(const Event& event) const = 0;
};

class DateSelector : public Selector {
public:
    DateSelector(Date from, Date to);
    bool matches(const Event& event) const override;

private:
    Date from_;
    Date to_;
};

class AllSelector : public Selector {
public:
    bool matches(const Event& event) const override;
};
