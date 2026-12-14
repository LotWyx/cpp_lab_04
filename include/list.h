#pragma once

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

namespace lab {

template <typename T>
class List {
    struct NodeBase {
        NodeBase* prev = nullptr;
        NodeBase* next = nullptr;
    };

    struct Node : NodeBase {
        T value;

        template <typename... Args>
        explicit Node(Args&&... args) : value(std::forward<Args>(args)...)
        {
        }
    };

    template <bool IsConst>
    class Iterator {
        friend class List;
        template <bool>
        friend class Iterator;

        using BasePtr = std::conditional_t<IsConst, const NodeBase*, NodeBase*>;
        using NodePtr = std::conditional_t<IsConst, const Node*, Node*>;

        BasePtr node_ = nullptr;

        explicit Iterator(BasePtr node) noexcept : node_(node) {}

    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using iterator_concept = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = std::conditional_t<IsConst, const T*, T*>;
        using reference = std::conditional_t<IsConst, const T&, T&>;

        Iterator() noexcept = default;

        template <bool OtherConst>
            requires(IsConst && !OtherConst)
        Iterator(const Iterator<OtherConst>& other) noexcept : node_(other.node_)
        {
        }

        reference operator*() const { return static_cast<NodePtr>(node_)->value; }
        pointer operator->() const { return &static_cast<NodePtr>(node_)->value; }

        Iterator& operator++() noexcept
        {
            node_ = node_->next;
            return *this;
        }

        Iterator operator++(int) noexcept
        {
            Iterator old = *this;
            ++*this;
            return old;
        }

        Iterator& operator--() noexcept
        {
            node_ = node_->prev;
            return *this;
        }

        Iterator operator--(int) noexcept
        {
            Iterator old = *this;
            --*this;
            return old;
        }

        friend bool operator==(const Iterator& a, const Iterator& b) noexcept
        {
            return a.node_ == b.node_;
        }
    };

public:
    using value_type = T;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference = T&;
    using const_reference = const T&;
    using iterator = Iterator<false>;
    using const_iterator = Iterator<true>;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    List() noexcept { resetSentinel(); }

    List(std::initializer_list<T> init) : List()
    {
        for (const T& value : init) {
            push_back(value);
        }
    }

    List(const List& other) : List()
    {
        for (const T& value : other) {
            push_back(value);
        }
    }

    List(List&& other) noexcept : List() { stealFrom(other); }

    ~List() { clear(); }

    List& operator=(const List& other)
    {
        if (this != &other) {
            List copy(other);
            swap(copy);
        }
        return *this;
    }

    List& operator=(List&& other) noexcept
    {
        if (this != &other) {
            clear();
            stealFrom(other);
        }
        return *this;
    }

    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }
    [[nodiscard]] size_type size() const noexcept { return size_; }

    reference front()
    {
        requireNotEmpty("List::front");
        return *begin();
    }

    const_reference front() const
    {
        requireNotEmpty("List::front");
        return *begin();
    }

    reference back()
    {
        requireNotEmpty("List::back");
        return *std::prev(end());
    }

    const_reference back() const
    {
        requireNotEmpty("List::back");
        return *std::prev(end());
    }

    iterator begin() noexcept { return iterator(sentinel_.next); }
    const_iterator begin() const noexcept { return const_iterator(sentinel_.next); }
    const_iterator cbegin() const noexcept { return begin(); }

    iterator end() noexcept { return iterator(&sentinel_); }
    const_iterator end() const noexcept { return const_iterator(&sentinel_); }
    const_iterator cend() const noexcept { return end(); }

    reverse_iterator rbegin() noexcept { return reverse_iterator(end()); }
    const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator(end()); }
    const_reverse_iterator crbegin() const noexcept { return rbegin(); }

    reverse_iterator rend() noexcept { return reverse_iterator(begin()); }
    const_reverse_iterator rend() const noexcept { return const_reverse_iterator(begin()); }
    const_reverse_iterator crend() const noexcept { return rend(); }

    void push_front(const T& value) { emplace(begin(), value); }
    void push_front(T&& value) { emplace(begin(), std::move(value)); }
    void push_back(const T& value) { emplace(end(), value); }
    void push_back(T&& value) { emplace(end(), std::move(value)); }

    template <typename... Args>
    reference emplace_back(Args&&... args)
    {
        return *emplace(end(), std::forward<Args>(args)...);
    }

    template <typename... Args>
    reference emplace_front(Args&&... args)
    {
        return *emplace(begin(), std::forward<Args>(args)...);
    }

    void pop_front()
    {
        requireNotEmpty("List::pop_front");
        erase(begin());
    }

    void pop_back()
    {
        requireNotEmpty("List::pop_back");
        erase(std::prev(end()));
    }

    iterator insert(const_iterator pos, const T& value) { return emplace(pos, value); }
    iterator insert(const_iterator pos, T&& value) { return emplace(pos, std::move(value)); }

    template <typename... Args>
    iterator emplace(const_iterator pos, Args&&... args)
    {
        Node* node = new Node(std::forward<Args>(args)...);
        linkBefore(mutableNode(pos), node);
        return iterator(node);
    }

    iterator erase(const_iterator pos)
    {
        if (pos.node_ == &sentinel_) {
            throw std::out_of_range("List::erase: cannot erase end()");
        }
        NodeBase* node = mutableNode(pos);
        NodeBase* next = node->next;
        unlink(node);
        delete static_cast<Node*>(node);
        return iterator(next);
    }

    iterator erase(const_iterator first, const_iterator last)
    {
        while (first != last) {
            first = erase(first);
        }
        return iterator(mutableNode(last));
    }

    void clear() noexcept
    {
        NodeBase* node = sentinel_.next;
        while (node != &sentinel_) {
            NodeBase* next = node->next;
            delete static_cast<Node*>(node);
            node = next;
        }
        resetSentinel();
        size_ = 0;
    }

    void splice(const_iterator pos, List& other, const_iterator it) noexcept
    {
        NodeBase* node = mutableNode(it);
        NodeBase* target = mutableNode(pos);
        if (node == target || node->next == target) {
            return;
        }
        other.unlink(node);
        linkBefore(target, node);
    }

    void swap(List& other) noexcept
    {
        if (this == &other) {
            return;
        }
        List tmp(std::move(other));
        other.stealFrom(*this);
        stealFrom(tmp);
    }

    friend void swap(List& a, List& b) noexcept { a.swap(b); }

    friend bool operator==(const List& a, const List& b)
    {
        return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin());
    }

private:
    NodeBase sentinel_;
    size_type size_ = 0;

    void resetSentinel() noexcept
    {
        sentinel_.prev = &sentinel_;
        sentinel_.next = &sentinel_;
    }

    void stealFrom(List& other) noexcept
    {
        if (other.empty()) {
            return;
        }
        sentinel_.next = other.sentinel_.next;
        sentinel_.prev = other.sentinel_.prev;
        sentinel_.next->prev = &sentinel_;
        sentinel_.prev->next = &sentinel_;
        size_ = other.size_;

        other.resetSentinel();
        other.size_ = 0;
    }

    void linkBefore(NodeBase* pos, NodeBase* node) noexcept
    {
        node->next = pos;
        node->prev = pos->prev;
        pos->prev->next = node;
        pos->prev = node;
        ++size_;
    }

    void unlink(NodeBase* node) noexcept
    {
        node->prev->next = node->next;
        node->next->prev = node->prev;
        node->prev = nullptr;
        node->next = nullptr;
        --size_;
    }

    static NodeBase* mutableNode(const_iterator it) noexcept
    {
        return const_cast<NodeBase*>(it.node_);
    }

    void requireNotEmpty(const char* where) const
    {
        if (empty()) {
            throw std::out_of_range(std::string(where) + ": list is empty");
        }
    }
};

}
