#include "event_tree.h"
#include "selector.h"

#include <algorithm>
#include <utility>

struct EventTree::Node {
    explicit Node(const Event& event)
        : event(std::make_shared<Event>(event)) {}

    std::shared_ptr<Event> event;
    std::unique_ptr<Node> left;
    std::unique_ptr<Node> right;
};

EventTree::EventTree() = default;
EventTree::~EventTree() = default;

EventTree::EventTree(EventTree&& other) noexcept
    : root_(std::move(other.root_)), size_(std::exchange(other.size_, 0)) {}

EventTree& EventTree::operator=(EventTree&& other) noexcept {
    if (this != &other) {
        root_ = std::move(other.root_);
        size_ = std::exchange(other.size_, 0);
    }
    return *this;
}

std::unique_ptr<EventTree::Node>& EventTree::findSlot(const Event& key) {
    auto* slot = &root_;
    while (*slot) {
        if (key == *(*slot)->event) {
            break;
        }
        slot = key < *(*slot)->event ? &(*slot)->left : &(*slot)->right;
    }
    return *slot;
}

bool EventTree::insert(const Event& event) {
    auto& slot = findSlot(event);
    if (slot) {
        return false;
    }
    slot = std::make_unique<Node>(event);
    ++size_;
    return true;
}

std::weak_ptr<const Event> EventTree::find(const Event& key) const {
    const Node* node = root_.get();
    while (node) {
        if (key == *node->event) {
            return node->event;
        }
        node = key < *node->event ? node->left.get() : node->right.get();
    }
    return {};
}

bool EventTree::erase(const Event& key) {
    auto& slot = findSlot(key);
    if (!slot) {
        return false;
    }

    if (!slot->left) {
        auto child = std::move(slot->right);
        slot = std::move(child);
    } else if (!slot->right) {
        auto child = std::move(slot->left);
        slot = std::move(child);
    } else {
        auto* successor = &slot->right;
        while ((*successor)->left) {
            successor = &(*successor)->left;
        }
        slot->event = std::move((*successor)->event);
        auto child = std::move((*successor)->right);
        *successor = std::move(child);
    }

    --size_;
    return true;
}

std::size_t EventTree::size() const noexcept {
    return size_;
}

std::size_t EventTree::nodeHeight(const Node* node) noexcept {
    if (!node) {
        return 0;
    }
    return 1 + std::max(nodeHeight(node->left.get()), nodeHeight(node->right.get()));
}

std::size_t EventTree::height() const noexcept {
    return nodeHeight(root_.get());
}

void EventTree::collect(const Node* node, const Selector* selector,
                        bool reverse, Selection& result) {
    if (!node) {
        return;
    }
    const Node* first = reverse ? node->right.get() : node->left.get();
    const Node* second = reverse ? node->left.get() : node->right.get();
    collect(first, selector, reverse, result);
    if (!selector || selector->matches(*node->event)) {
        result.pushBack(node->event);
    }
    collect(second, selector, reverse, result);
}

Selection EventTree::inOrder() const {
    Selection result;
    collect(root_.get(), nullptr, false, result);
    return result;
}

Selection EventTree::reverseOrder() const {
    Selection result;
    collect(root_.get(), nullptr, true, result);
    return result;
}

Selection EventTree::select(const Selector& selector) const {
    Selection result;
    collect(root_.get(), &selector, false, result);
    return result;
}
