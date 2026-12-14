#include "hash_map.h"

#include <boost/container_hash/hash.hpp>
#include <gtest/gtest.h>

#include <map>
#include <stdexcept>
#include <string>
#include <utility>

using lab::HashMap;

namespace {

struct ConstantHash {
    std::size_t operator()(int) const noexcept { return 42; }
};

struct Point {
    int x = 0;
    int y = 0;
    friend bool operator==(const Point&, const Point&) = default;
};

std::size_t hash_value(const Point& p)
{
    std::size_t seed = 0;
    boost::hash_combine(seed, p.x);
    boost::hash_combine(seed, p.y);
    return seed;
}

template <typename Map>
std::map<typename Map::key_type, typename Map::mapped_type> toStdMap(const Map& map)
{
    return {map.begin(), map.end()};
}

}

TEST(HashMap, Methods)
{
    HashMap<std::string, int> map;
    EXPECT_EQ(map.bucket_count(), 8u);
    EXPECT_FLOAT_EQ(map.max_load_factor(), 1.0f);

    EXPECT_TRUE(map.insert("one", 1).second);
    map["two"] = 2;
    EXPECT_EQ(map.size(), 2u);
    EXPECT_FALSE(map.empty());
    EXPECT_FLOAT_EQ(map.load_factor(), 2.0f / 8.0f);

    EXPECT_EQ(map["missing"], 0);
    EXPECT_EQ(map.size(), 3u);

    EXPECT_EQ(map.at("one"), 1);
    EXPECT_THROW(map.at("none"), std::out_of_range);

    auto it = map.find("two");
    ASSERT_NE(it, map.end());
    EXPECT_EQ(it->second, 2);
    EXPECT_EQ(map.find("none"), map.end());

    EXPECT_EQ(map.count("one"), 1u);
    EXPECT_EQ(map.count("none"), 0u);

    EXPECT_EQ(map.erase("one"), 1u);
    EXPECT_EQ(map.erase("one"), 0u);
    EXPECT_EQ(map.size(), 2u);

    map.rehash(50);
    EXPECT_EQ(map.bucket_count(), 50u);

    map.max_load_factor(0.5f);
    EXPECT_FLOAT_EQ(map.max_load_factor(), 0.5f);
    EXPECT_THROW(map.max_load_factor(0.0f), std::invalid_argument);

    map.reserve(100);
    EXPECT_GE(map.bucket_count(), 200u);

    map.clear();
    EXPECT_TRUE(map.empty());
    EXPECT_EQ(map.size(), 0u);

    HashMap<Point, std::string> points;
    points[{56, 84}] = "Tomsk";
    EXPECT_EQ(points.at({56, 84}), "Tomsk");
    EXPECT_FALSE(points.insert({56, 84}, "dup").second);
}

TEST(HashMap, EmptyTable)
{
    HashMap<int, int> map;
    EXPECT_TRUE(map.empty());
    EXPECT_EQ(map.begin(), map.end());
    EXPECT_EQ(map.find(1), map.end());
    EXPECT_EQ(map.count(1), 0u);
    EXPECT_EQ(map.erase(1), 0u);
    EXPECT_THROW(map.at(1), std::out_of_range);
}

TEST(HashMap, RemoveLastElement)
{
    HashMap<int, int> map;
    map[1] = 10;
    EXPECT_EQ(map.erase(1), 1u);
    EXPECT_TRUE(map.empty());
    EXPECT_EQ(map.begin(), map.end());

    map[2] = 20;
    EXPECT_EQ(map.at(2), 20);
}

TEST(HashMap, DuplicateKeys)
{
    HashMap<std::string, int> map;
    map.insert("key", 1);
    auto [it, inserted] = map.insert("key", 2);
    EXPECT_FALSE(inserted);
    EXPECT_EQ(it->second, 1);
    EXPECT_EQ(map.size(), 1u);
}

TEST(HashMap, Collisions)
{
    HashMap<int, int, ConstantHash> map;
    for (int i = 0; i < 10; ++i) {
        map[i] = i * 10;
    }
    EXPECT_EQ(map.size(), 10u);
    EXPECT_EQ(map.bucket_size(map.bucket(0)), 10u);
    for (int i = 0; i < 10; ++i) {
        EXPECT_EQ(map.at(i), i * 10);
    }

    EXPECT_EQ(map.erase(5), 1u);
    EXPECT_FALSE(map.count(5));
    EXPECT_EQ(map.at(6), 60);
}

TEST(HashMap, IterateAllElements)
{
    HashMap<int, int> map;
    for (int i = 0; i < 20; ++i) {
        map[i] = i * i;
    }

    std::map<int, int> seen;
    for (const auto& [key, value] : map) {
        seen[key] = value;
    }
    EXPECT_EQ(seen.size(), 20u);
    for (int i = 0; i < 20; ++i) {
        EXPECT_EQ(seen[i], i * i);
    }
}

TEST(HashMap, CopyAndMove)
{
    HashMap<std::string, int> original;
    original["a"] = 1;
    original["b"] = 2;

    HashMap<std::string, int> copy(original);
    copy["a"] = 100;
    EXPECT_EQ(original.at("a"), 1);
    EXPECT_EQ(copy.at("a"), 100);

    HashMap<std::string, int> assigned;
    assigned = original;
    EXPECT_EQ(toStdMap(assigned), toStdMap(original));

    HashMap<std::string, int> moved(std::move(copy));
    EXPECT_EQ(moved.at("a"), 100);
    EXPECT_TRUE(copy.empty());

    HashMap<std::string, int> moveAssigned;
    moveAssigned = std::move(moved);
    EXPECT_EQ(moveAssigned.size(), 2u);
    EXPECT_TRUE(moved.empty());
}

TEST(HashMap, Rehash)
{
    HashMap<int, int> map;
    for (int i = 0; i < 8; ++i) {
        map[i] = i;
    }
    EXPECT_EQ(map.bucket_count(), 8u);

    map[8] = 8;
    EXPECT_EQ(map.bucket_count(), 16u);
    EXPECT_LE(map.load_factor(), map.max_load_factor());

    const auto before = toStdMap(map);
    map.rehash(101);
    EXPECT_EQ(map.bucket_count(), 101u);
    EXPECT_EQ(toStdMap(map), before);
}
