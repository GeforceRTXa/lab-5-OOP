#pragma once

#include "event.h"

#include <cstddef>
#include <iosfwd>
#include <memory>

class Selection {
public:
    Selection() = default;
    Selection(const Selection& other);
    Selection(Selection&& other) noexcept;
    Selection& operator=(const Selection& other);
    Selection& operator=(Selection&& other) noexcept;
    ~Selection() = default;

    std::size_t size() const noexcept;
    std::size_t capacity() const noexcept;
    bool empty() const noexcept;
    std::weak_ptr<const Event> operator[](std::size_t index) const;
    void pushBack(std::weak_ptr<const Event> event);

private:
    std::unique_ptr<std::weak_ptr<const Event>[]> items_;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;

    void grow();
};

std::ostream& operator<<(std::ostream& out, const Selection& selection);
