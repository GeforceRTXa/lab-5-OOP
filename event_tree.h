#pragma once

#include "selection.h"

#include <cstddef>
#include <memory>

class Selector;

class EventTree {
public:
    EventTree();
    EventTree(const EventTree&) = delete;
    EventTree& operator=(const EventTree&) = delete;
    EventTree(EventTree&& other) noexcept;
    EventTree& operator=(EventTree&& other) noexcept;
    ~EventTree();

    bool insert(const Event& event);
    std::weak_ptr<const Event> find(const Event& key) const;
    bool erase(const Event& key);
    std::size_t size() const noexcept;
    std::size_t height() const noexcept;

    Selection inOrder() const;
    Selection reverseOrder() const;
    Selection select(const Selector& selector) const;

private:
    struct Node;
    std::unique_ptr<Node> root_;
    std::size_t size_ = 0;

    std::unique_ptr<Node>& findSlot(const Event& key);
    static std::size_t nodeHeight(const Node* node) noexcept;
    static void collect(const Node* node, const Selector* selector,
                        bool reverse, Selection& result);
};
