#pragma once

#include "list.h"

#include <boost/container_hash/hash.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace lab {

template <typename K,
          typename V,
          typename Hash = boost::hash<K>,
          typename KeyEqual = std::equal_to<K>>
class HashMap {
public:
    using key_type = K;
    using mapped_type = V;
    using value_type = std::pair<const K, V>;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using hasher = Hash;
    using key_equal = KeyEqual;
    using reference = value_type&;
    using const_reference = const value_type&;

    static constexpr size_type kDefaultBucketCount = 8;
    static constexpr float kDefaultMaxLoadFactor = 1.0f;

private:
    using Bucket = List<value_type>;
    using Buckets = std::vector<Bucket>;

    template <bool IsConst>
    class Iterator {
        friend class HashMap;
        template <bool>
        friend class Iterator;

        using BucketPtr = std::conditional_t<IsConst, const Bucket*, Bucket*>;
        using ListIt = std::conditional_t<IsConst,
                                          typename Bucket::const_iterator,
                                          typename Bucket::iterator>;

        BucketPtr bucket_ = nullptr;
        BucketPtr last_ = nullptr;
        ListIt it_{};

        Iterator(BucketPtr bucket, BucketPtr last, ListIt it) noexcept
            : bucket_(bucket), last_(last), it_(it)
        {
        }

        void skipEmptyBuckets() noexcept
        {
            while (bucket_ != last_ && it_ == bucket_->end()) {
                ++bucket_;
                it_ = (bucket_ != last_) ? bucket_->begin() : ListIt{};
            }
        }

    public:
        using iterator_category = std::forward_iterator_tag;
        using iterator_concept = std::forward_iterator_tag;
        using value_type = HashMap::value_type;
        using difference_type = std::ptrdiff_t;
        using pointer = std::conditional_t<IsConst, const value_type*, value_type*>;
        using reference = std::conditional_t<IsConst, const value_type&, value_type&>;

        Iterator() noexcept = default;

        template <bool OtherConst>
            requires(IsConst && !OtherConst)
        Iterator(const Iterator<OtherConst>& other) noexcept
            : bucket_(other.bucket_), last_(other.last_), it_(other.it_)
        {
        }

        reference operator*() const { return *it_; }
        pointer operator->() const { return &*it_; }

        Iterator& operator++() noexcept
        {
            ++it_;
            skipEmptyBuckets();
            return *this;
        }

        Iterator operator++(int) noexcept
        {
            Iterator old = *this;
            ++*this;
            return old;
        }

        friend bool operator==(const Iterator& a, const Iterator& b) noexcept
        {
            return a.bucket_ == b.bucket_ && a.it_ == b.it_;
        }
    };

public:
    using iterator = Iterator<false>;
    using const_iterator = Iterator<true>;

    HashMap() : HashMap(kDefaultBucketCount) {}

    explicit HashMap(size_type bucket_count,
                     const Hash& hash = Hash(),
                     const KeyEqual& equal = KeyEqual())
        : buckets_(std::max<size_type>(bucket_count, 1)), hash_(hash), equal_(equal)
    {
    }

    HashMap(std::initializer_list<value_type> init) : HashMap()
    {
        reserve(init.size());
        for (const value_type& kv : init) {
            insert(kv);
        }
    }

    HashMap(const HashMap& other) = default;

    HashMap(HashMap&& other) noexcept
        : buckets_(std::move(other.buckets_)),
          size_(std::exchange(other.size_, 0)),
          maxLoadFactor_(other.maxLoadFactor_),
          hash_(other.hash_),
          equal_(other.equal_)
    {
        other.buckets_.clear();
    }

    ~HashMap() = default;

    HashMap& operator=(const HashMap& other)
    {
        if (this != &other) {
            HashMap copy(other);
            swap(copy);
        }
        return *this;
    }

    HashMap& operator=(HashMap&& other) noexcept
    {
        if (this != &other) {
            HashMap moved(std::move(other));
            swap(moved);
        }
        return *this;
    }

    void swap(HashMap& other) noexcept
    {
        using std::swap;
        swap(buckets_, other.buckets_);
        swap(size_, other.size_);
        swap(maxLoadFactor_, other.maxLoadFactor_);
        swap(hash_, other.hash_);
        swap(equal_, other.equal_);
    }

    friend void swap(HashMap& a, HashMap& b) noexcept { a.swap(b); }

    iterator begin() noexcept
    {
        if (buckets_.empty()) {
            return end();
        }
        iterator it(buckets_.data(), lastBucket(), buckets_.front().begin());
        it.skipEmptyBuckets();
        return it;
    }

    const_iterator begin() const noexcept
    {
        if (buckets_.empty()) {
            return end();
        }
        const_iterator it(buckets_.data(), lastBucket(), buckets_.front().begin());
        it.skipEmptyBuckets();
        return it;
    }

    const_iterator cbegin() const noexcept { return begin(); }

    iterator end() noexcept { return iterator(lastBucket(), lastBucket(), {}); }
    const_iterator end() const noexcept { return const_iterator(lastBucket(), lastBucket(), {}); }
    const_iterator cend() const noexcept { return end(); }

    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }
    [[nodiscard]] size_type size() const noexcept { return size_; }

    std::pair<iterator, bool> insert(const key_type& key, const mapped_type& value)
    {
        return tryEmplace(key, value);
    }

    std::pair<iterator, bool> insert(key_type&& key, mapped_type&& value)
    {
        return tryEmplace(std::move(key), std::move(value));
    }

    std::pair<iterator, bool> insert(const value_type& kv)
    {
        return tryEmplace(kv.first, kv.second);
    }

    template <typename... Args>
    std::pair<iterator, bool> try_emplace(const key_type& key, Args&&... args)
    {
        return tryEmplace(key, std::forward<Args>(args)...);
    }

    mapped_type& operator[](const key_type& key) { return tryEmplace(key).first->second; }
    mapped_type& operator[](key_type&& key) { return tryEmplace(std::move(key)).first->second; }

    mapped_type& at(const key_type& key)
    {
        iterator it = find(key);
        if (it == end()) {
            throw std::out_of_range("HashMap::at: key not found");
        }
        return it->second;
    }

    const mapped_type& at(const key_type& key) const
    {
        const_iterator it = find(key);
        if (it == end()) {
            throw std::out_of_range("HashMap::at: key not found");
        }
        return it->second;
    }

    iterator find(const key_type& key)
    {
        if (buckets_.empty()) {
            return end();
        }
        const size_type index = bucketIndex(key);
        Bucket& bucket = buckets_[index];
        auto it = findInBucket(bucket, key);
        if (it == bucket.end()) {
            return end();
        }
        return iterator(&bucket, lastBucket(), it);
    }

    const_iterator find(const key_type& key) const
    {
        if (buckets_.empty()) {
            return end();
        }
        const size_type index = bucketIndex(key);
        const Bucket& bucket = buckets_[index];
        auto it = findInBucket(bucket, key);
        if (it == bucket.end()) {
            return end();
        }
        return const_iterator(&bucket, lastBucket(), it);
    }

    size_type count(const key_type& key) const { return find(key) != end() ? 1 : 0; }
    bool contains(const key_type& key) const { return find(key) != end(); }

    size_type erase(const key_type& key)
    {
        if (buckets_.empty()) {
            return 0;
        }
        Bucket& bucket = buckets_[bucketIndex(key)];
        auto it = findInBucket(bucket, key);
        if (it == bucket.end()) {
            return 0;
        }
        bucket.erase(it);
        --size_;
        return 1;
    }

    iterator erase(const_iterator pos)
    {
        if (pos == cend()) {
            throw std::out_of_range("HashMap::erase: cannot erase end()");
        }
        Bucket* bucket = buckets_.data() + (pos.bucket_ - buckets_.data());
        iterator next(bucket, lastBucket(), bucket->erase(pos.it_));
        --size_;
        next.skipEmptyBuckets();
        return next;
    }

    void clear() noexcept
    {
        for (Bucket& bucket : buckets_) {
            bucket.clear();
        }
        size_ = 0;
    }

    size_type bucket_count() const noexcept { return buckets_.size(); }

    size_type bucket_size(size_type n) const
    {
        if (n >= buckets_.size()) {
            throw std::out_of_range("HashMap::bucket_size: bad bucket index");
        }
        return buckets_[n].size();
    }

    size_type bucket(const key_type& key) const
    {
        if (buckets_.empty()) {
            throw std::logic_error("HashMap::bucket: table has no buckets");
        }
        return bucketIndex(key);
    }

    float load_factor() const noexcept
    {
        return buckets_.empty() ? 0.0f
                                : static_cast<float>(size_) / static_cast<float>(buckets_.size());
    }

    float max_load_factor() const noexcept { return maxLoadFactor_; }

    void max_load_factor(float value)
    {
        if (!(value > 0.0f) || !std::isfinite(value)) {
            throw std::invalid_argument("HashMap::max_load_factor: must be a positive number");
        }
        maxLoadFactor_ = value;
        if (load_factor() > maxLoadFactor_) {
            rehash(0);
        }
    }

    void rehash(size_type count)
    {
        const size_type newCount = std::max({count, minBucketsFor(size_), size_type{1}});
        if (newCount == buckets_.size()) {
            return;
        }

        Buckets newBuckets(newCount);
        for (Bucket& oldBucket : buckets_) {
            while (!oldBucket.empty()) {
                auto node = oldBucket.begin();
                Bucket& target = newBuckets[hash_(node->first) % newCount];
                target.splice(target.end(), oldBucket, node);
            }
        }
        buckets_.swap(newBuckets);
    }

    void reserve(size_type count) { rehash(minBucketsFor(count)); }

    hasher hash_function() const { return hash_; }
    key_equal key_eq() const { return equal_; }

    friend bool operator==(const HashMap& a, const HashMap& b)
    {
        if (a.size() != b.size()) {
            return false;
        }
        for (const value_type& kv : a) {
            auto it = b.find(kv.first);
            if (it == b.end() || !(it->second == kv.second)) {
                return false;
            }
        }
        return true;
    }

private:
    Buckets buckets_;
    size_type size_ = 0;
    float maxLoadFactor_ = kDefaultMaxLoadFactor;
    Hash hash_;
    KeyEqual equal_;

    Bucket* lastBucket() noexcept { return buckets_.data() + buckets_.size(); }
    const Bucket* lastBucket() const noexcept { return buckets_.data() + buckets_.size(); }

    size_type bucketIndex(const key_type& key) const { return hash_(key) % buckets_.size(); }

    size_type minBucketsFor(size_type elements) const
    {
        return static_cast<size_type>(
            std::ceil(static_cast<double>(elements) / static_cast<double>(maxLoadFactor_)));
    }

    template <typename BucketT>
    auto findInBucket(BucketT& bucket, const key_type& key) const
    {
        return std::find_if(bucket.begin(), bucket.end(), [&](const value_type& kv) {
            return equal_(kv.first, key);
        });
    }

    void growFor(size_type newSize)
    {
        if (buckets_.empty()) {
            rehash(std::max(kDefaultBucketCount, minBucketsFor(newSize)));
        } else if (static_cast<double>(newSize) >
                   static_cast<double>(maxLoadFactor_) * static_cast<double>(buckets_.size())) {
            rehash(std::max(buckets_.size() * 2, minBucketsFor(newSize)));
        }
    }

    template <typename KeyArg, typename... Args>
    std::pair<iterator, bool> tryEmplace(KeyArg&& key, Args&&... args)
    {
        if (iterator it = find(key); it != end()) {
            return {it, false};
        }

        growFor(size_ + 1);

        Bucket& bucket = buckets_[bucketIndex(key)];
        auto it = bucket.emplace(bucket.end(),
                                 std::piecewise_construct,
                                 std::forward_as_tuple(std::forward<KeyArg>(key)),
                                 std::forward_as_tuple(std::forward<Args>(args)...));
        ++size_;
        return {iterator(&bucket, lastBucket(), it), true};
    }
};

}
