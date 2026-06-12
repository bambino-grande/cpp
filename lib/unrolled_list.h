#pragma once

#include <memory>
#include <stdexcept>
#include <iterator>
#include <initializer_list>
#include <algorithm>
#include <cstddef>
#include <utility>
#include <type_traits>
#include <new>

struct BaseNode {
    BaseNode* prev;
    BaseNode* next;
    BaseNode() : prev(this), next(this) {}
};

template<typename T, std::size_t Capacity>
struct Node : public BaseNode {
    std::size_t count;
    alignas(T) std::byte values[Capacity * sizeof(T)];

    Node() : count(0) {}
};

template<typename T, std::size_t NodeMaxSize = 10, typename Allocator = std::allocator<T>>
class unrolled_list {
public:
    using value_type      = T;
    using allocator_type  = Allocator;
    using size_type       = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference       = T&;
    using const_reference = const T&;
private:
    using NodeAlloc = typename std::allocator_traits<Allocator>::template rebind_alloc<Node<T, NodeMaxSize>>;
    using NodeAllocTraits = std::allocator_traits<NodeAlloc>;

    BaseNode* sentinel_;
    size_type size_;

    NodeAlloc nodeAlloc_;
    Allocator elemAlloc_;

    static T* get_ptr(Node<T, NodeMaxSize>* node, size_type i) {
        return reinterpret_cast<T*>(node->values + i * sizeof(T));
    }
    static const T* get_ptr(const Node<T, NodeMaxSize>* node, size_type i) {
        return reinterpret_cast<const T*>(node->values + i * sizeof(T));
    }

    Node<T, NodeMaxSize>* create_node() {
        Node<T, NodeMaxSize>* n = NodeAllocTraits::allocate(nodeAlloc_, 1);
        try {
            NodeAllocTraits::construct(nodeAlloc_, n);
        } catch (...) {
            NodeAllocTraits::deallocate(nodeAlloc_, n, 1);
            throw;
        }
        return n;
    }

    void destroy_node(Node<T, NodeMaxSize>* n) noexcept {
        NodeAllocTraits::destroy(nodeAlloc_, n);
        NodeAllocTraits::deallocate(nodeAlloc_, n, 1);
    }

    void insert_node_before(BaseNode* newNode, BaseNode* pos) {
        newNode->prev = pos->prev;
        newNode->next = pos;
        pos->prev->next = newNode;
        pos->prev = newNode;
    }

    void remove_node(Node<T, NodeMaxSize>* n) {
        n->prev->next = n->next;
        n->next->prev = n->prev;
        destroy_node(n);
    }

    void destroy_elements(Node<T, NodeMaxSize>* node, size_type cnt) noexcept {
        for (size_type i = 0; i < cnt; ++i)
            get_ptr(node, i)->~T();
    }


    Node<T, NodeMaxSize>* insert_into_node(Node<T, NodeMaxSize>* node, size_type idx, const T& value) {
        Node<T, NodeMaxSize>* new_node = create_node();
        size_type newCount = node->count + 1;
        size_type i = 0;
        try {
            for (i = 0; i < idx; ++i) {
                new (new_node->values + i * sizeof(T)) T(*get_ptr(node, i));
            }
            new (new_node->values + idx * sizeof(T)) T(value);
            for (i = idx; i < node->count; ++i) {
                new (new_node->values + (i + 1) * sizeof(T)) T(*get_ptr(node, i));
            }
        } catch (...) {
            destroy_elements(new_node, (i < idx ? i : i + 1));
            destroy_node(new_node);
            throw;
        }
        new_node->count = newCount;
        new_node->prev = node->prev;
        new_node->next = node->next;
        node->prev->next = new_node;
        node->next->prev = new_node;
        destroy_elements(node, node->count);
        destroy_node(node);
        return new_node;
    }


    void split_node(Node<T, NodeMaxSize>* node, Node<T, NodeMaxSize>*& right) {
        size_type mid = node->count / 2;
        right = create_node();
        size_type rightCount = node->count - mid;
        size_type i = 0;
        try {
            for (i = 0; i < rightCount; ++i) {
                new (right->values + i * sizeof(T)) T(*get_ptr(node, mid + i));
            }
        } catch (...) {
            destroy_elements(right, i);
            destroy_node(right);
            throw;
        }
        right->count = rightCount;
        node->count = mid;
        right->prev = node;
        right->next = node->next;
        node->next->prev = right;
        node->next = right;
    }

public:
    class iterator {
        friend class unrolled_list;
    private:
        BaseNode* node_;
        size_type index_;
        unrolled_list* container_;

        iterator(BaseNode* n, size_type idx, unrolled_list* c)  : node_(n), index_(idx), container_(c) {}
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type        = T;
        using difference_type   = std::ptrdiff_t;
        using pointer           = T*;
        using reference         = T&;

        iterator() : node_(nullptr), index_(0), container_(nullptr) {}

        reference operator*() const {
            return *get_ptr(static_cast<Node<T, NodeMaxSize>*>(node_), index_);
        }
        pointer operator->() const {
            return get_ptr(static_cast<Node<T, NodeMaxSize>*>(node_), index_);
        }

        iterator& operator++() {
            if (node_ == container_->sentinel_) 
                return *this;
            Node<T, NodeMaxSize>* n = static_cast<Node<T, NodeMaxSize>*>(node_);
            if (index_ + 1 < n->count)
                ++index_;
            else {
                node_ = n->next;
                index_ = 0;
            }
            return *this;
        }

        iterator operator++(int) {
            iterator tmp = *this;
            ++(*this);
            return tmp;
        }
        iterator& operator--() {
            if (node_ == container_->sentinel_) {
                node_ = container_->sentinel_->prev;
                index_ = static_cast<Node<T, NodeMaxSize>*>(node_)->count - 1;
            } 
            else if (index_ > 0)
                --index_;
            else {
                node_ = static_cast<Node<T, NodeMaxSize>*>(node_)->prev;
                index_ = static_cast<Node<T, NodeMaxSize>*>(node_)->count - 1;
            }
            return *this;
        }
        iterator operator--(int) {
            iterator tmp = *this;
            --(*this);
            return tmp;
        }
        
        bool operator==(const iterator& other) const {
            return (node_ == other.node_) && (index_ == other.index_) && (container_ == other.container_);
        }
        
        bool operator!=(const iterator& other) const {
            return !(*this == other);
        }
    };

    class const_iterator {
        friend class unrolled_list;
    private:
        const BaseNode* node_;
        size_type index_;
        const unrolled_list* container_;

        const_iterator(const BaseNode* n, size_type idx, const unrolled_list* c): node_(n), index_(idx), container_(c) {}
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type        = T;
        using difference_type   = std::ptrdiff_t;
        using pointer           = const T*;
        using reference         = const T&;

        const_iterator() : node_(nullptr), index_(0), container_(nullptr) {}
        const_iterator(const iterator& it) : node_(it.node_), index_(it.index_), container_(it.container_) {}

        reference operator*() const {
            return *get_ptr(static_cast<const Node<T, NodeMaxSize>*>(node_), index_);
        }
        pointer operator->() const {
            return get_ptr(static_cast<const Node<T, NodeMaxSize>*>(node_), index_);
        }

        const_iterator& operator++() {
            if (node_ == container_->sentinel_) 
                return *this;
            const Node<T, NodeMaxSize>* n = static_cast<const Node<T, NodeMaxSize>*>(node_);
            if (index_ + 1 < n->count)
                ++index_;
            else {
                node_ = n->next;
                index_ = 0;
            }
            return *this;
        }
        const_iterator operator++(int) {
            const_iterator tmp = *this;
            ++(*this);
            return tmp;
        }
        const_iterator& operator--() {
            if (node_ == container_->sentinel_) {
                node_ = container_->sentinel_->prev;
                index_ = static_cast<const Node<T, NodeMaxSize>*>(node_)->count - 1;
            } 
            else if (index_ > 0)
                --index_;
            else {
                node_ = static_cast<const Node<T, NodeMaxSize>*>(node_)->prev;
                index_ = static_cast<const Node<T, NodeMaxSize>*>(node_)->count - 1;
            }
            return *this;
        }
        const_iterator operator--(int) {
            const_iterator tmp = *this;
            --(*this);
            return tmp;
        }
        bool operator==(const const_iterator& other) const {
            return (node_ == other.node_) && (index_ == other.index_) && (container_ == other.container_);
        }
        bool operator!=(const const_iterator& other) const {
            return !(*this == other);
        }
    };

    using reverse_iterator       = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;
    
    unrolled_list() 
        : sentinel_(new BaseNode()), size_(0), nodeAlloc_(), elemAlloc_() {}
    
    explicit unrolled_list(const Allocator& alloc) 
        : sentinel_(new BaseNode()), size_(0), nodeAlloc_(alloc), elemAlloc_(alloc) {}
    
    unrolled_list(size_type n, const T& value, const Allocator& alloc = Allocator()) 
        : unrolled_list(alloc){
        for (size_type i = 0; i < n; ++i)
            push_back(value);
    }
    
    unrolled_list(std::initializer_list<T> il, const Allocator& alloc = Allocator()) 
        : unrolled_list(alloc){
        for (const T& x : il)
            push_back(x);
    }
    
    template<typename InputIt>
    unrolled_list(InputIt first, InputIt last, const Allocator& alloc = Allocator()) 
        : unrolled_list(alloc){
        for (; first != last; ++first)
            push_back(*first);
    }
    
    unrolled_list(const unrolled_list& other)
        : unrolled_list(std::allocator_traits<Allocator>::select_on_container_copy_construction(other.elemAlloc_)){
        for (auto it = other.begin(); it != other.end(); ++it)
            push_back(*it);
    }
    
    unrolled_list(unrolled_list&& other, const Allocator& alloc)
        : unrolled_list(alloc){
        for (auto it = other.begin(); it != other.end(); ++it)
            push_back(*it);
    }
    unrolled_list& operator=(const unrolled_list& other) {
        if (this == &other)
            return *this;
        unrolled_list tmp(other);
        swap(tmp);
        return *this;
    }
    ~unrolled_list() {
        clear();
        delete sentinel_;
    }
    Allocator get_allocator() const noexcept{
        return elemAlloc_; 
    }

    iterator begin() noexcept{
        return iterator(sentinel_->next, 0, this); 
    }
    iterator end() noexcept{
        return iterator(sentinel_, 0, this);
    }
    const_iterator begin() const noexcept{
        return cbegin();
    }
    const_iterator end() const noexcept{
        return cend();
    }
    const_iterator cbegin() const noexcept{
        return const_iterator(sentinel_->next, 0, this);
    }   
    const_iterator cend() const noexcept{
        return const_iterator(sentinel_, 0, this);
    }
    reverse_iterator rbegin() noexcept{
        return reverse_iterator(end());
    }
    reverse_iterator rend() noexcept{
        return reverse_iterator(begin());
    }
    const_reverse_iterator rbegin() const noexcept{
        return const_reverse_iterator(end());
    }
    const_reverse_iterator rend() const noexcept{
        return const_reverse_iterator(begin());
    }
    const_reverse_iterator crbegin() const noexcept{
        return const_reverse_iterator(cend());
    }
    const_reverse_iterator crend() const noexcept{ 
        return const_reverse_iterator(cbegin());
    }

    bool empty() const noexcept{ 
        return size_ == 0; 
    }
    size_type size() const noexcept{
        return size_; 
    }
    size_type max_size() const noexcept{ 
        return static_cast<size_type>(-1); 
    }

    reference front() {
        if (empty())
            throw std::out_of_range("unrolled_list::front() empty");
        auto* firstNode = static_cast<Node<T, NodeMaxSize>*>(sentinel_->next);
        return *get_ptr(firstNode, 0);
    }
    const_reference front() const {
        if (empty())
            throw std::out_of_range("unrolled_list::front() const empty");
        auto* firstNode = static_cast<const Node<T, NodeMaxSize>*>(sentinel_->next);
        return *get_ptr(firstNode, 0);
    }
    reference back() {
        if (empty())
            throw std::out_of_range("unrolled_list::back() empty");
        auto* lastNode = static_cast<Node<T, NodeMaxSize>*>(sentinel_->prev);
        return *get_ptr(lastNode, lastNode->count - 1);
    }
    const_reference back() const {
        if (empty())
            throw std::out_of_range("unrolled_list::back() const empty");
        auto* lastNode = static_cast<const Node<T, NodeMaxSize>*>(sentinel_->prev);
        return *get_ptr(lastNode, lastNode->count - 1);
    }

    void clear() noexcept {
        BaseNode* cur = sentinel_->next;
        while (cur != sentinel_) {
            auto* nd = static_cast<Node<T, NodeMaxSize>*>(cur);
            destroy_elements(nd, nd->count);
            BaseNode* nxt = cur->next;
            destroy_node(nd);
            cur = nxt;
        }
        sentinel_->next = sentinel_;
        sentinel_->prev = sentinel_;
        size_ = 0;
    }
    void swap(unrolled_list& other) noexcept {
        using std::swap;
        swap(sentinel_, other.sentinel_);
        swap(size_, other.size_);
        swap(nodeAlloc_, other.nodeAlloc_);
        swap(elemAlloc_, other.elemAlloc_);
    }

    void push_back(const T& value) {
        Node<T, NodeMaxSize>* last;
        if (sentinel_->prev == sentinel_) {
            last = create_node();
            insert_node_before(last, sentinel_);
        } else {
            last = static_cast<Node<T, NodeMaxSize>*>(sentinel_->prev);
        }
        if (last->count < NodeMaxSize) {
            new (last->values + last->count * sizeof(T)) T(value);
            ++last->count;
        } else {
            Node<T, NodeMaxSize>* newNode = create_node();
            try {
                new (newNode->values) T(value);
            } catch (...) {
                destroy_node(newNode);
                throw;
            }
            newNode->count = 1;
            newNode->prev = last;
            newNode->next = sentinel_;
            last->next = newNode;
            sentinel_->prev = newNode;
            last = newNode;
        }
        ++size_;
    }

    void push_front(const T& value) {
        if (sentinel_->next == sentinel_) {
            Node<T, NodeMaxSize>* first = create_node();
            try {
                new (first->values) T(value);
            } catch (...) {
                destroy_node(first);
                throw;
            }
            first->count = 1;
            insert_node_before(first, sentinel_->next);
            ++size_;
        } else {
            Node<T, NodeMaxSize>* first = static_cast<Node<T, NodeMaxSize>*>(sentinel_->next);
            if (first->count < NodeMaxSize) {
                Node<T, NodeMaxSize>* newNode = insert_into_node(first, 0, value);
                (void)newNode;
                ++size_;
            } else {
                Node<T, NodeMaxSize>* newNode = create_node();
                try {
                    new (newNode->values) T(value);
                } catch (...) {
                    destroy_node(newNode);
                    throw;
                }
                newNode->count = 1;
                insert_node_before(newNode, static_cast<BaseNode*>(first));
                ++size_;
            }
        }
    }

    void pop_back() {
        if (empty())
            throw std::out_of_range("pop_back on empty");
        auto* last = static_cast<Node<T, NodeMaxSize>*>(sentinel_->prev);
        get_ptr(last, last->count - 1)->~T();
        --last->count;
        --size_;
        if (last->count == 0)
            remove_node(last);
    }

    void pop_front() {
        if (empty())
            throw std::out_of_range("pop_front on empty");
        auto* first = static_cast<Node<T, NodeMaxSize>*>(sentinel_->next);
        get_ptr(first, 0)->~T();
        for (size_type i = 1; i < first->count; ++i) {
            new (first->values + (i - 1) * sizeof(T)) T(*get_ptr(first, i));
            get_ptr(first, i)->~T();
        }
        --first->count;
        --size_;
        if (first->count == 0)
            remove_node(first);
    }


    iterator insert(const_iterator cpos, const T& value) {
        if (cpos.node_ == sentinel_) {
            push_back(value);
            auto* nd = static_cast<Node<T, NodeMaxSize>*>(sentinel_->prev);
            return iterator(nd, nd->count - 1, this);
        }
        Node<T, NodeMaxSize>* target = static_cast<Node<T, NodeMaxSize>*>(const_cast<BaseNode*>(cpos.node_));
        size_type idx = cpos.index_;
        if (target->count < NodeMaxSize) {
            Node<T, NodeMaxSize>* new_node = insert_into_node(target, idx, value);
            ++size_;
            return iterator(new_node, idx, this);
        } else {
            Node<T, NodeMaxSize>* right = nullptr;
            split_node(target, right);
            if (idx <= target->count) {
                Node<T, NodeMaxSize>* new_node = insert_into_node(target, idx, value);
                ++size_;
                return iterator(new_node, idx, this);
            } else {
                size_type new_idx = idx - target->count;
                Node<T, NodeMaxSize>* new_node = insert_into_node(right, new_idx, value);
                ++size_;
                return iterator(new_node, new_idx, this);
            }
        }
    }

    iterator insert(const_iterator cpos, size_type count, const T& value) {
        iterator firstInserted = insert(cpos, value);
        iterator it = firstInserted;
        for (size_type i = 1; i < count; ++i)
            it = insert(++it, value);
        return firstInserted;
    }

    iterator erase(const_iterator cpos) {
        if (cpos.node_ == sentinel_)
            throw std::out_of_range("erase on end iterator");
        auto* node = static_cast<Node<T, NodeMaxSize>*>(const_cast<BaseNode*>(cpos.node_));
        size_type idx = cpos.index_;
        get_ptr(node, idx)->~T();
        for (size_type i = idx + 1; i < node->count; ++i) {
            new (node->values + (i - 1) * sizeof(T)) T(*get_ptr(node, i));
            get_ptr(node, i)->~T();
        }
        --node->count;
        --size_;
        iterator res(node, idx, this);
        if (node->count == 0) {
            BaseNode* next = node->next;
            remove_node(node);
            res.node_ = next;
            res.index_ = 0;
        }
        return res;
    }

    iterator erase(const_iterator first, const_iterator last) {
        iterator it = const_cast<iterator>(first);
        while (it != last)
            it = erase(it);
        return it;
    }

    void assign(size_type n, const T& value) {
        unrolled_list tmp(elemAlloc_);
        for (size_type i = 0; i < n; ++i)
            tmp.push_back(value);
        swap(tmp);
    }
    template<typename InputIt>
    void assign(InputIt first, InputIt last) {
        unrolled_list tmp(elemAlloc_);
        for (; first != last; ++first)
            tmp.push_back(*first);
        swap(tmp);
    }
    void assign(std::initializer_list<T> il) { 
        assign(il.begin(), il.end()); 
    }


    bool operator==(const unrolled_list& other) const {
        if (size_ != other.size_)
            return false;
        auto it1 = cbegin(), it2 = other.cbegin();
        while (it1 != cend() && it2 != other.cend()) {
            if (*it1 != *it2)
                return false;
            ++it1;
            ++it2;
        }
        return true;
    }
    bool operator!=(const unrolled_list& other) const { 
        return !(*this == other); 
    }
};
