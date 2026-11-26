#pragma once

#include <cstddef>

// A minimal doubly linked list that stores keys in order.
// Eviction policies use it to remember which key should be evicted next.
//
// Design notes:
// - Two sentinel nodes (head_ and tail_) sit at the ends of the list, so
//   inserting or removing a node never needs special cases for "list is
//   empty" or "node is first/last".
// - The list owns its nodes: they are created with new in pushFront and
//   deleted in erase/clear. The destructor calls clear(), so nothing leaks
//   (RAII).
// - Copying and moving are disabled. The sentinels live inside the object,
//   so a copied or moved list would point at the old object's sentinels.
//
// Key must be default-constructible (the sentinels hold an unused Key{}).
template <typename Key>
class DoublyLinkedList {
public:
    struct Node {
        Key key;
        Node* prev = nullptr;
        Node* next = nullptr;

        explicit Node(const Key& k) : key(k) {}
    };

    DoublyLinkedList() {
        head_.next = &tail_;
        tail_.prev = &head_;
    }

    ~DoublyLinkedList() { clear(); }

    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;
    DoublyLinkedList(DoublyLinkedList&&) = delete;
    DoublyLinkedList& operator=(DoublyLinkedList&&) = delete;

    // Adds a key at the front and returns its node. O(1).
    Node* pushFront(const Key& key) {
        Node* node = new Node(key);
        linkAfter(&head_, node);
        ++size_;
        return node;
    }

    // Moves an existing node to the front. O(1): only pointers change.
    void moveToFront(Node* node) {
        unlink(node);
        linkAfter(&head_, node);
    }

    // Removes a node and frees it. O(1).
    void erase(Node* node) {
        unlink(node);
        delete node;
        --size_;
    }

    // Last real node (the one just before the tail sentinel), or nullptr.
    Node* back() const { return size_ == 0 ? nullptr : tail_.prev; }

    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

    // Frees every node. O(n).
    void clear() {
        Node* current = head_.next;
        while (current != &tail_) {
            Node* next = current->next;
            delete current;
            current = next;
        }
        head_.next = &tail_;
        tail_.prev = &head_;
        size_ = 0;
    }

    // Visits keys from front to back. O(n); used for printing and tests.
    template <typename Fn>
    void forEach(Fn fn) const {
        for (const Node* current = head_.next; current != &tail_; current = current->next) {
            fn(current->key);
        }
    }

private:
    static void linkAfter(Node* position, Node* node) {
        node->prev = position;
        node->next = position->next;
        position->next->prev = node;
        position->next = node;
    }

    static void unlink(Node* node) {
        node->prev->next = node->next;
        node->next->prev = node->prev;
        node->prev = nullptr;
        node->next = nullptr;
    }

    Node head_{Key{}};
    Node tail_{Key{}};
    std::size_t size_ = 0;
};
