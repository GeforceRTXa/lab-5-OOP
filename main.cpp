#include "event_tree.h"
#include "selector.h"

#include <iostream>

int main() {
    EventTree tree;
    tree.insert(Event("Conference", Date(2026, 12, 12)));
    tree.insert(Event("Lecture", Date(2026, 11, 25)));
    tree.insert(Event("Workshop", Date(2027, 1, 10)));
    tree.insert(Event("Exam", Date(2026, 12, 23)));
    tree.insert(Event("Meeting", Date(2026, 12, 1)));
    tree.insert(Event("Seminar", Date(2027, 1, 1)));

    std::cout << "In-order traversal:\n" << tree.inOrder();
    std::cout << "Reverse traversal:\n" << tree.reverseOrder();

    const DateSelector december(Date(2026, 12, 1), Date(2027, 1, 1));
    const Selection selected = tree.select(december);
    std::cout << "Events in [2026-12-01, 2027-01-01):\n" << selected;

    tree.erase(Event(Date(2026, 12, 12)));
    std::cout << "Same selection after removing 2026-12-12:\n" << selected;
}
