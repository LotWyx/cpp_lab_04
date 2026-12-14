#include "list.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <iterator>
#include <stdexcept>
#include <utility>
#include <vector>

using lab::List;

namespace {

std::vector<int> toVector(const List<int>& list)
{
    return {list.begin(), list.end()};
}

}

TEST(List, Methods)
{
    List<int> list;
    list.push_back(2);
    list.push_back(3);
    list.push_front(1);
    EXPECT_EQ(list.size(), 3u);
    EXPECT_FALSE(list.empty());
    EXPECT_EQ(list.front(), 1);
    EXPECT_EQ(list.back(), 3);

    auto it = list.insert(std::find(list.begin(), list.end(), 3), 10);
    EXPECT_EQ(*it, 10);
    EXPECT_EQ(toVector(list), (std::vector<int>{1, 2, 10, 3}));

    it = list.erase(it);
    EXPECT_EQ(*it, 3);
    EXPECT_EQ(toVector(list), (std::vector<int>{1, 2, 3}));

    list.pop_front();
    list.pop_back();
    EXPECT_EQ(toVector(list), std::vector<int>{2});

    list.clear();
    EXPECT_TRUE(list.empty());
    EXPECT_EQ(list.size(), 0u);
}

TEST(List, EmptyList)
{
    List<int> list;
    EXPECT_TRUE(list.empty());
    EXPECT_EQ(list.begin(), list.end());
    EXPECT_THROW(list.front(), std::out_of_range);
    EXPECT_THROW(list.back(), std::out_of_range);
    EXPECT_THROW(list.pop_front(), std::out_of_range);
    EXPECT_THROW(list.pop_back(), std::out_of_range);
    EXPECT_THROW(list.erase(list.end()), std::out_of_range);

    list.push_back(1);
    EXPECT_EQ(list.front(), 1);
}

TEST(List, RemoveLastElement)
{
    List<int> list{42};
    list.pop_back();
    EXPECT_TRUE(list.empty());
    EXPECT_EQ(list.begin(), list.end());

    list.push_front(7);
    EXPECT_EQ(list.erase(list.begin()), list.end());
    EXPECT_TRUE(list.empty());

    list.push_back(1);
    list.push_back(2);
    EXPECT_EQ(toVector(list), (std::vector<int>{1, 2}));
}

TEST(List, Iterators)
{
    List<int> list{1, 2, 3, 4};

    std::vector<int> forward;
    for (auto it = list.begin(); it != list.end(); ++it) {
        forward.push_back(*it);
    }
    EXPECT_EQ(forward, (std::vector<int>{1, 2, 3, 4}));

    std::vector<int> backward;
    for (auto it = list.end(); it != list.begin();) {
        --it;
        backward.push_back(*it);
    }
    EXPECT_EQ(backward, (std::vector<int>{4, 3, 2, 1}));

    for (auto it = list.begin(); it != list.end(); ++it) {
        *it *= 10;
    }
    List<int>::const_iterator cit = list.cbegin();
    EXPECT_EQ(*cit, 10);
    EXPECT_EQ(cit, list.begin());
    EXPECT_NE(++cit, list.cend());

    std::reverse(list.begin(), list.end());
    EXPECT_EQ(toVector(list), (std::vector<int>{40, 30, 20, 10}));
}

TEST(List, CopyAndMove)
{
    List<int> original{1, 2, 3};

    List<int> copy(original);
    copy.push_back(4);
    EXPECT_EQ(toVector(original), (std::vector<int>{1, 2, 3}));
    EXPECT_EQ(toVector(copy), (std::vector<int>{1, 2, 3, 4}));

    List<int> assigned{9};
    assigned = original;
    EXPECT_EQ(toVector(assigned), (std::vector<int>{1, 2, 3}));

    List<int> moved(std::move(copy));
    EXPECT_EQ(toVector(moved), (std::vector<int>{1, 2, 3, 4}));
    EXPECT_TRUE(copy.empty());

    List<int> moveAssigned{9};
    moveAssigned = std::move(moved);
    EXPECT_EQ(toVector(moveAssigned), (std::vector<int>{1, 2, 3, 4}));
    EXPECT_EQ(*std::prev(moveAssigned.end()), 4);
    EXPECT_TRUE(moved.empty());
}
