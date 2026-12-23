#include "event_tree.h"
#include "selector.h"

#include <gtest/gtest.h>
#include <initializer_list>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

namespace {

// Дерево высоты 4, у преемника корня есть правый ребёнок (16).
EventTree sampleTree() {
    EventTree tree;
    tree.insert(Event("Root", Date(2026, 12, 12)));
    tree.insert(Event("Left", Date(2026, 12, 5)));
    tree.insert(Event("Right", Date(2026, 12, 20)));
    tree.insert(Event("Leaf", Date(2026, 12, 1)));
    tree.insert(Event("Successor", Date(2026, 12, 15)));
    tree.insert(Event("Child", Date(2026, 12, 16)));
    return tree;
}

Event key(int day) {
    return Event(Date(2026, 12, day));
}

void expectDays(const Selection& selection, std::initializer_list<int> days) {
    ASSERT_EQ(selection.size(), days.size());
    std::size_t index = 0;
    for (int day : days) {
        const auto event = selection[index++].lock();
        ASSERT_TRUE(event);
        EXPECT_EQ(event->date(), Date(2026, 12, day));
    }
}

TEST(EventTest, GregorianDatesAndLexicographicComparison) {
    EXPECT_THROW(Date(2026, 2, 29), std::invalid_argument);
    EXPECT_THROW(Date(1900, 2, 29), std::invalid_argument);
    EXPECT_NO_THROW(Date(2000, 2, 29));
    EXPECT_NO_THROW(Date(2028, 2, 29));
    EXPECT_THROW(Date(2026, 13, 1), std::invalid_argument);
    EXPECT_THROW(Date(2026, 4, 31), std::invalid_argument);
    EXPECT_THROW(Date(0, 1, 1), std::invalid_argument);
    EXPECT_THROW(Date(2026, 1, 0), std::invalid_argument);
    EXPECT_LT(Date(2026, 12, 31), Date(2027, 1, 1));
    EXPECT_LT(Date(2026, 11, 30), Date(2026, 12, 1));
    EXPECT_LT(Date(2026, 12, 1), Date(2026, 12, 2));
    const Event first("First", Date(2026, 12, 1));
    const Event second("Second", Date(2026, 12, 1));
    EXPECT_EQ(first, second);
    EXPECT_FALSE(first < second);
    EXPECT_FALSE(second < first);
}

TEST(EventTest, LiveCounterTracksCopyAndMoveConstruction) {
    ASSERT_EQ(Event::liveCount(), 0);
    {
        Event first("Original", Date(2026, 1, 1));
        Event copy(first);
        Event moved(std::move(copy));
        EXPECT_EQ(moved.name(), "Original");
        EXPECT_EQ(Event::liveCount(), 3);
        first = moved;
        EXPECT_EQ(Event::liveCount(), 3);
    }
    EXPECT_EQ(Event::liveCount(), 0);
}

TEST(EventTreeTest, InsertRejectsDuplicateKey) {
    EventTree tree;
    EXPECT_TRUE(tree.insert(Event("First", Date(2026, 12, 12))));
    EXPECT_EQ(tree.size(), 1u);
    EXPECT_FALSE(tree.insert(Event("Another name", Date(2026, 12, 12))));
    EXPECT_EQ(tree.size(), 1u);
    EXPECT_TRUE(tree.insert(key(1)));
    EXPECT_EQ(tree.size(), 2u);
}

TEST(EventTreeTest, FindReturnsStoredRecord) {
    const EventTree tree = sampleTree();
    const auto found = tree.find(key(12)).lock();
    ASSERT_TRUE(found);
    EXPECT_EQ(found->name(), "Root");
}

TEST(EventTreeTest, FindMissingKey) {
    const EventTree tree = sampleTree();
    EXPECT_TRUE(tree.find(key(2)).expired());
    EXPECT_FALSE(tree.find(key(2)).lock());
}

TEST(EventTreeTest, FindAfterRemoval) {
    EventTree tree = sampleTree();
    const auto reference = tree.find(key(12));
    ASSERT_TRUE(tree.erase(key(12)));
    EXPECT_TRUE(tree.find(key(12)).expired());
    EXPECT_TRUE(reference.expired());
}

TEST(EventTreeTest, Height) {
    EventTree tree;
    EXPECT_EQ(tree.height(), 0u);
    tree.insert(key(12));
    EXPECT_EQ(tree.height(), 1u);
    tree.insert(key(1));
    tree.insert(key(2));
    EXPECT_EQ(tree.height(), 3u);
    EXPECT_EQ(sampleTree().height(), 4u);
}

TEST(EventTreeTest, TraversalsHaveCorrectOrder) {
    const EventTree tree = sampleTree();
    expectDays(tree.inOrder(), {1, 5, 12, 15, 16, 20});
    expectDays(tree.reverseOrder(), {20, 16, 15, 12, 5, 1});
}

TEST(EventTreeTest, EraseLeaf) {
    EventTree tree = sampleTree();
    EXPECT_TRUE(tree.erase(key(1)));
    EXPECT_EQ(tree.size(), 5u);
    expectDays(tree.inOrder(), {5, 12, 15, 16, 20});
}

TEST(EventTreeTest, EraseNodeWithOneChild) {
    EventTree tree = sampleTree();
    EXPECT_TRUE(tree.erase(key(5)));
    EXPECT_EQ(tree.size(), 5u);
    expectDays(tree.inOrder(), {1, 12, 15, 16, 20});

    EXPECT_TRUE(tree.erase(key(15)));
    EXPECT_EQ(tree.size(), 4u);
    expectDays(tree.inOrder(), {1, 12, 16, 20});
}

TEST(EventTreeTest, EraseNodeWithTwoChildrenPreservesSuccessorIdentity) {
    EventTree tree = sampleTree();
    const auto successor = tree.find(key(15));
    const auto removed = tree.find(key(12));
    EXPECT_TRUE(tree.erase(key(12)));
    EXPECT_EQ(tree.size(), 5u);
    expectDays(tree.inOrder(), {1, 5, 15, 16, 20});
    EXPECT_TRUE(removed.expired());
    EXPECT_FALSE(successor.expired());
    EXPECT_EQ(successor.lock(), tree.find(key(15)).lock());
}

TEST(EventTreeTest, EraseRootWithOneChildAndLastNode) {
    EventTree tree;
    tree.insert(key(12));
    tree.insert(key(15));
    EXPECT_TRUE(tree.erase(key(12)));
    EXPECT_EQ(tree.size(), 1u);
    EXPECT_EQ(tree.height(), 1u);
    expectDays(tree.inOrder(), {15});
    EXPECT_TRUE(tree.erase(key(15)));
    EXPECT_EQ(tree.size(), 0u);
    EXPECT_EQ(tree.height(), 0u);
    EXPECT_TRUE(tree.inOrder().empty());
}

TEST(EventTreeTest, EraseMissingKey) {
    EventTree tree = sampleTree();
    EXPECT_FALSE(tree.erase(key(2)));
    EXPECT_EQ(tree.size(), 6u);
    expectDays(tree.inOrder(), {1, 5, 12, 15, 16, 20});
}

TEST(SelectorTest, HalfOpenIntervalIncludesLowerAndExcludesUpper) {
    const EventTree tree = sampleTree();
    const DateSelector selector(Date(2026, 12, 5), Date(2026, 12, 16));
    const Selection result = tree.select(selector);
    expectDays(result, {5, 12, 15});
    ASSERT_EQ(result.size(), 3u);
    const auto left = result[0].lock();
    const auto root = result[1].lock();
    const auto successor = result[2].lock();
    ASSERT_TRUE(left && root && successor);
    EXPECT_EQ(left->name(), "Left");
    EXPECT_EQ(root->name(), "Root");
    EXPECT_EQ(successor->name(), "Successor");
}

TEST(SelectorTest, EmptyTreeAndNoMatches) {
    const DateSelector selector(Date(2027, 1, 1), Date(2027, 2, 1));
    const EventTree emptyTree;
    EXPECT_TRUE(emptyTree.select(selector).empty());
    const EventTree tree = sampleTree();
    const Selection result = tree.select(selector);
    EXPECT_TRUE(result.empty());
    EXPECT_EQ(result.capacity(), 0u);
    EXPECT_THROW(result[0], std::out_of_range);
}

TEST(SelectorTest, EqualAndReversedBounds) {
    const DateSelector empty(Date(2026, 12, 5), Date(2026, 12, 5));
    EXPECT_TRUE(sampleTree().select(empty).empty());
    EXPECT_THROW(DateSelector(Date(2027, 1, 1), Date(2026, 1, 1)),
                 std::invalid_argument);
}

TEST(SelectorTest, DifferentCriteriaAndUnchangedTree) {
    const EventTree tree = sampleTree();
    const auto size = tree.size();
    const auto height = tree.height();
    const auto before = tree.inOrder();
    const DateSelector dateSelector(Date(2026, 12, 5), Date(2026, 12, 15));
    const AllSelector allSelector;
    expectDays(tree.select(dateSelector), {5, 12});
    expectDays(tree.select(allSelector), {1, 5, 12, 15, 16, 20});
    EXPECT_EQ(tree.size(), size);
    EXPECT_EQ(tree.height(), height);
    const Selection after = tree.inOrder();
    ASSERT_EQ(after.size(), before.size());
    for (std::size_t i = 0; i < before.size(); ++i) {
        EXPECT_EQ(after[i].lock(), before[i].lock());
    }
}

TEST(SelectionTest, CapacityDoublesAndIndexIsChecked) {
    const EventTree tree = sampleTree();
    Selection result;
    EXPECT_EQ(result.capacity(), 0u);
    result.pushBack(tree.find(key(1)));
    EXPECT_EQ(result.capacity(), 1u);
    result.pushBack(tree.find(key(5)));
    EXPECT_EQ(result.capacity(), 2u);
    result.pushBack(tree.find(key(12)));
    EXPECT_EQ(result.capacity(), 4u);
    expectDays(result, {1, 5, 12});
    EXPECT_THROW(result[3], std::out_of_range);
}

TEST(SelectionTest, CopyAndCopyAssignmentOwnIndependentArrays) {
    EventTree tree = sampleTree();
    Selection original = tree.inOrder();
    Selection copy(original);
    Selection assigned;
    assigned = original;
    EXPECT_EQ(copy.capacity(), original.capacity());
    EXPECT_EQ(assigned.size(), original.size());

    original.pushBack(tree.find(key(20)));
    EXPECT_EQ(original.size(), 7u);
    EXPECT_EQ(copy.size(), 6u);
    EXPECT_EQ(assigned.size(), 6u);

    EXPECT_TRUE(tree.erase(key(1)));
    EXPECT_TRUE(original[0].expired());
    EXPECT_TRUE(copy[0].expired());
    EXPECT_TRUE(assigned[0].expired());
    const auto copiedEvent = copy[1].lock();
    const auto assignedEvent = assigned[1].lock();
    ASSERT_TRUE(copiedEvent && assignedEvent);
    EXPECT_EQ(copiedEvent->name(), "Left");
    EXPECT_EQ(assignedEvent->name(), "Left");
}

TEST(SelectionTest, MoveConstructionAndAssignmentEmptySource) {
    const EventTree tree = sampleTree();
    Selection original = tree.inOrder();
    const auto capacity = original.capacity();
    Selection moved(std::move(original));
    EXPECT_TRUE(original.empty());
    EXPECT_EQ(original.capacity(), 0u);
    EXPECT_EQ(moved.capacity(), capacity);
    expectDays(moved, {1, 5, 12, 15, 16, 20});

    Selection assigned = tree.reverseOrder();
    assigned = std::move(moved);
    EXPECT_TRUE(moved.empty());
    EXPECT_EQ(moved.capacity(), 0u);
    expectDays(assigned, {1, 5, 12, 15, 16, 20});
    original.pushBack(tree.find(key(1)));
    expectDays(original, {1});
}

TEST(SelectionTest, RemovedRecordExpiresWithoutChangingSelectionSize) {
    EventTree tree = sampleTree();
    Selection selection = tree.inOrder();
    EXPECT_TRUE(tree.erase(key(12)));
    EXPECT_EQ(selection.size(), 6u);
    EXPECT_TRUE(selection[2].expired());
    EXPECT_FALSE(selection[2].lock());
    EXPECT_FALSE(selection[3].expired());
    std::ostringstream out;
    out << selection;
    EXPECT_NE(out.str().find("[expired]"), std::string::npos);
}

TEST(EventTreeTest, MoveTransfersOwnershipAndEmptiesSource) {
    static_assert(!std::is_copy_constructible_v<EventTree>);
    static_assert(!std::is_copy_assignable_v<EventTree>);
    EventTree original = sampleTree();
    const auto reference = original.find(key(12));
    EventTree moved(std::move(original));
    EXPECT_EQ(original.size(), 0u);
    EXPECT_EQ(original.height(), 0u);
    EXPECT_EQ(moved.size(), 6u);
    EXPECT_EQ(reference.lock(), moved.find(key(12)).lock());

    EventTree assigned;
    assigned.insert(key(3));
    const auto oldReference = assigned.find(key(3));
    assigned = std::move(moved);
    EXPECT_TRUE(oldReference.expired());
    EXPECT_EQ(moved.size(), 0u);
    EXPECT_TRUE(moved.inOrder().empty());
    expectDays(assigned.inOrder(), {1, 5, 12, 15, 16, 20});
    EXPECT_TRUE(original.insert(key(7)));
    expectDays(original.inOrder(), {7});
}

TEST(EventTreeTest, LiveCountAfterEraseAndDestruction) {
    ASSERT_EQ(Event::liveCount(), 0);
    Selection selection;
    {
        EventTree tree = sampleTree();
        EXPECT_EQ(Event::liveCount(), 6);
        selection = tree.inOrder();
        EXPECT_EQ(Event::liveCount(), 6);
        EXPECT_TRUE(tree.erase(key(12)));
        EXPECT_EQ(Event::liveCount(), 5);
        EXPECT_TRUE(tree.erase(key(1)));
        EXPECT_EQ(Event::liveCount(), 4);
    }
    EXPECT_EQ(Event::liveCount(), 0);
    for (std::size_t i = 0; i < selection.size(); ++i) {
        EXPECT_TRUE(selection[i].expired());
    }
}

} // namespace
