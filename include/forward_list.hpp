#pragma once

#include <memory>
#include <memory_resource>

template <class T, class allocator_type>
    requires std::is_default_constructible_v<T> &&
            std::is_same_v<allocator_type, std::pmr::polymorphic_allocator<T>>
class ForwardList {
private:
    struct Node;
    using NodeAllocator = typename std::allocator_traits<allocator_type>::template rebind_alloc<Node>;

    struct NodeDeleter {
        NodeAllocator* allocator;

        NodeDeleter(NodeAllocator* alloc = nullptr) : allocator(alloc) {}

        void operator()(Node* node) const {
            if (node && allocator) {
                std::allocator_traits<NodeAllocator>::destroy(*allocator, node);
                allocator->deallocate(node, 1);
            }
        }
    };
    using NodePtr = std::unique_ptr<Node, NodeDeleter>;

    struct Node {
        T data;
        NodePtr next;

        Node(const T& value, Node* next_node = nullptr) : data(value), next(next_node, NodeDeleter(nullptr)) {}

        Node(T&& value, Node* next_node = nullptr) : data(std::move(value)), next(next_node, NodeDeleter(nullptr)) {}
    };

    NodeAllocator node_allocator;
    NodePtr head;
    size_t list_size;

    NodePtr create_node(const T& value) {
        Node* raw_node = node_allocator.allocate(1);
        try {
            std::allocator_traits<NodeAllocator>::construct(node_allocator, raw_node, value);
            raw_node->next.get_deleter().allocator = &node_allocator;
        } catch (...) {
            node_allocator.deallocate(raw_node, 1);
            throw;
        }
        return NodePtr(raw_node, NodeDeleter(&node_allocator));
    }

    NodePtr create_node(T&& value) {
        Node* raw_node = node_allocator.allocate(1);
        try {
            std::allocator_traits<NodeAllocator>::construct(node_allocator, raw_node, std::move(value));
            raw_node->next.get_deleter().allocator = &node_allocator;
        } catch (...) {
            node_allocator.deallocate(raw_node, 1);
            throw;
        }
        return NodePtr(raw_node, NodeDeleter(&node_allocator));
    }

public:
    ForwardList(allocator_type alloc = {}) : node_allocator(alloc), head(nullptr, NodeDeleter(&node_allocator)), list_size(0) {}

    ForwardList(const ForwardList& other) : node_allocator(other.node_allocator), head(nullptr, NodeDeleter(&node_allocator)), list_size(0) {
        if (other.head == nullptr) {
            return;
        }

        head = create_node(other.head->data);
        list_size = 1;

        Node* current = head.get();
        Node* other_current = other.head->next.get();

        while (other_current != nullptr) {
            current->next = create_node(other_current->data);
            current = current->next.get();
            other_current = other_current->next.get();
            list_size++;
        }
    }

    ForwardList(ForwardList&& other) noexcept : node_allocator(std::move(other.node_allocator)), head(std::move(other.head)), list_size(other.list_size) {
        head.get_deleter().allocator = &node_allocator;
        other.list_size = 0;
        other.head = nullptr;
    }

    ~ForwardList() {
        clear();
    }

    void push_front(const T& value) {
        NodePtr new_node = create_node(value);
        new_node->next = std::move(head);
        head = std::move(new_node);
        list_size++;
    }

    void push_front(T&& value) {
        NodePtr new_node = create_node(std::move(value));
        new_node->next = std::move(head);
        head = std::move(new_node);
        list_size++;
    }

    void pop_front() {
        if (!head) {
            throw std::logic_error("Попытка удаления из пустого списка");
        }

        NodePtr old_head = std::move(head);
        head = std::move(old_head->next);
        list_size--;
    }

    T& front() {
        if (!head) {
            throw std::logic_error("Список пуст");
        }
        return head->data;
    }

    const T& front() const {
        if (!head) {
            throw std::logic_error("Список пуст");
        }
        return head->data;
    }

    bool empty() const {
        return head == nullptr;
    }

    size_t size() const {
        return list_size;
    }

    void clear() {
        while (head) {
            NodePtr next_node = std::move(head->next);
            head.reset();
            head = std::move(next_node);
        }
        list_size = 0;
    }

    class Iterator {
    private:
        Node* current;

    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = T*;
        using reference = T&;

        Iterator(Node* node) : current(node) {}

        reference operator*() const { return current->data; }
        pointer operator->() const { return &(current->data); }

        Iterator& operator++() {
            current = current->next.get();
            return *this;
        }

        Iterator operator++(int) {
            Iterator temp = *this;
            current = current->next.get();
            return temp;
        }

        bool operator==(const Iterator& other) const { return current == other.current; }
        bool operator!=(const Iterator& other) const { return current != other.current; }
    };

    Iterator begin() { return Iterator(head.get()); }
    Iterator end() { return Iterator(nullptr); }
};
