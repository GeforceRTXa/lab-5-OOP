#include "selection.h"

#include <limits>
#include <ostream>
#include <stdexcept>
#include <utility>

Selection::Selection(const Selection& other)
    : size_(other.size_), capacity_(other.capacity_) {
    if (capacity_ != 0) {
        items_ = std::make_unique<std::weak_ptr<const Event>[]>(capacity_);
        for (std::size_t i = 0; i < size_; ++i) {
            items_[i] = other.items_[i];
        }
    }
}

Selection::Selection(Selection&& other) noexcept
    : items_(std::move(other.items_)),
      size_(std::exchange(other.size_, 0)),
      capacity_(std::exchange(other.capacity_, 0)) {}

Selection& Selection::operator=(const Selection& other) {
    if (this != &other) {
        Selection copy(other);
        *this = std::move(copy);
    }
    return *this;
}

Selection& Selection::operator=(Selection&& other) noexcept {
    if (this != &other) {
        items_ = std::move(other.items_);
        size_ = std::exchange(other.size_, 0);
        capacity_ = std::exchange(other.capacity_, 0);
    }
    return *this;
}

std::size_t Selection::size() const noexcept { return size_; }
std::size_t Selection::capacity() const noexcept { return capacity_; }
bool Selection::empty() const noexcept { return size_ == 0; }

std::weak_ptr<const Event> Selection::operator[](std::size_t index) const {
    if (index >= size_) {
        throw std::out_of_range("Selection index out of range");
    }
    return items_[index];
}

void Selection::grow() {
    if (capacity_ > std::numeric_limits<std::size_t>::max() / 2) {
        throw std::length_error("Selection capacity overflow");
    }
    const std::size_t nextCapacity = capacity_ == 0 ? 1 : capacity_ * 2;
    auto storage = std::make_unique<std::weak_ptr<const Event>[]>(nextCapacity);
    for (std::size_t i = 0; i < size_; ++i) {
        storage[i] = std::move(items_[i]);
    }
    items_ = std::move(storage);
    capacity_ = nextCapacity;
}

void Selection::pushBack(std::weak_ptr<const Event> event) {
    if (size_ == capacity_) {
        grow();
    }
    items_[size_++] = std::move(event);
}

std::ostream& operator<<(std::ostream& out, const Selection& selection) {
    out << selection.size() << '\n';
    for (std::size_t i = 0; i < selection.size(); ++i) {
        if (auto event = selection[i].lock()) {
            out << *event << '\n';
        } else {
            out << "[expired]\n";
        }
    }
    return out;
}
