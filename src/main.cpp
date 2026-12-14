#include "hash_map.h"
#include "list.h"

#include <boost/container_hash/hash.hpp>

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <numeric>
#include <sstream>
#include <string>

namespace {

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

std::ostream& operator<<(std::ostream& os, const Point& p)
{
    return os << '(' << p.x << ", " << p.y << ')';
}

template <typename Range>
void printRange(const std::string& title, const Range& range)
{
    std::cout << title << ": [";
    bool first = true;
    for (const auto& value : range) {
        std::cout << (first ? "" : ", ") << value;
        first = false;
    }
    std::cout << "]\n";
}

void section(const std::string& title)
{
    std::cout << "\n=== " << title << " ===\n";
}

void demoList()
{
    section("List<T>");

    lab::List<int> list;
    std::cout << "empty() = " << std::boolalpha << list.empty() << ", size() = " << list.size() << '\n';

    list.push_back(20);
    list.push_back(30);
    list.push_front(10);
    list.push_back(40);
    printRange("push_front/push_back", list);
    std::cout << "front() = " << list.front() << ", back() = " << list.back()
              << ", size() = " << list.size() << '\n';

    auto pos = std::find(list.begin(), list.end(), 30);
    list.insert(pos, 25);
    printRange("insert(25) перед 30", list);

    list.erase(std::find(list.begin(), list.end(), 20));
    printRange("erase(20)", list);

    list.pop_front();
    list.pop_back();
    printRange("pop_front + pop_back", list);

    lab::List<int> numbers{5, 3, 8, 1, 9, 2};
    printRange("numbers", numbers);

    std::cout << "обратный обход: [";
    for (auto it = numbers.rbegin(); it != numbers.rend(); ++it) {
        std::cout << *it << (std::next(it) != numbers.rend() ? ", " : "");
    }
    std::cout << "]\n";

    std::cout << "std::accumulate = " << std::accumulate(numbers.cbegin(), numbers.cend(), 0) << '\n';
    std::cout << "std::max_element = " << *std::max_element(numbers.begin(), numbers.end()) << '\n';
    std::cout << "std::distance = " << std::distance(numbers.begin(), numbers.end()) << '\n';

    std::reverse(numbers.begin(), numbers.end());
    printRange("std::reverse", numbers);

    for (int& value : numbers) {
        value *= 10;
    }
    printRange("изменение через iterator (*10)", numbers);

    lab::List<int> copy = numbers;
    lab::List<int> moved = std::move(numbers);
    printRange("копия", copy);
    printRange("перемещённый", moved);
    std::cout << "исходный после перемещения: size() = " << numbers.size() << '\n';

    copy.clear();
    std::cout << "clear(): empty() = " << copy.empty() << '\n';
}

void demoHashMap()
{
    section("HashMap<K, V>");

    lab::HashMap<std::string, int> wordCount;
    std::cout << "bucket_count() = " << wordCount.bucket_count()
              << ", max_load_factor() = " << wordCount.max_load_factor() << '\n';

    const std::string text =
        "to be or not to be that is the question whether tis nobler in the mind to suffer";
    std::istringstream words(text);
    for (std::string word; words >> word;) {
        const std::size_t bucketsBefore = wordCount.bucket_count();
        ++wordCount[word];
        if (wordCount.bucket_count() != bucketsBefore) {
            std::cout << "  авто-рехеширование: " << bucketsBefore << " -> "
                      << wordCount.bucket_count() << " бакетов (size = " << wordCount.size() << ")\n";
        }
    }

    std::cout << "size() = " << wordCount.size() << ", bucket_count() = " << wordCount.bucket_count()
              << ", load_factor() = " << std::fixed << std::setprecision(3) << wordCount.load_factor()
              << '\n';

    std::cout << "at(\"to\") = " << wordCount.at("to") << ", count(\"be\") = " << wordCount.count("be")
              << ", count(\"xyz\") = " << wordCount.count("xyz") << '\n';

    auto [it, inserted] = wordCount.insert("to", 100);
    std::cout << "insert(\"to\", 100): inserted = " << inserted << ", значение = " << it->second << '\n';

    std::cout << "erase(\"question\") = " << wordCount.erase("question")
              << ", erase(\"question\") ещё раз = " << wordCount.erase("question") << '\n';

    try {
        (void)wordCount.at("missing");
    } catch (const std::out_of_range& e) {
        std::cout << "at(\"missing\") -> std::out_of_range: " << e.what() << '\n';
    }

    std::cout << "распределение по бакетам:\n";
    for (std::size_t i = 0; i < wordCount.bucket_count(); ++i) {
        std::cout << "  [" << std::setw(2) << i << "] " << std::string(wordCount.bucket_size(i), '*') << '\n';
    }

    wordCount.rehash(64);
    std::cout << "rehash(64): bucket_count() = " << wordCount.bucket_count()
              << ", load_factor() = " << wordCount.load_factor() << ", size() = " << wordCount.size() << '\n';

    wordCount.max_load_factor(0.1f);
    std::cout << "max_load_factor(0.1): bucket_count() = " << wordCount.bucket_count() << '\n';

    section("HashMap с пользовательским ключом (Point + boost::hash_combine)");

    lab::HashMap<Point, std::string> cities;
    cities[{0, 0}] = "Origin";
    cities.insert({56, 84}, "Tomsk");
    cities.insert({55, 37}, "Moscow");

    for (const auto& [point, name] : cities) {
        std::cout << "  " << point << " -> " << name << "  (bucket " << cities.bucket(point) << ")\n";
    }
    std::cout << "find({56, 84}) -> " << cities.find({56, 84})->second << '\n';
    std::cout << "boost::hash<Point>{}({56, 84}) = " << boost::hash<Point>{}({56, 84}) << '\n';
}

}

int main()
{
    demoList();
    demoHashMap();
    return 0;
}
