#ifndef STACK_H
#define STACK_H

template <typename T>
struct StackNode {
    T data;
    StackNode<T>* next;
};

// Cau truc Ngan xep (LIFO - Phuc vu chuc nang hoan tac huy ve / Undo)
template <typename T>
class MyStack {
private:
    StackNode<T>* topNode;
    int currentSize;

    // Cam copy nong de tranh loi giai phong bo nho 2 lan (double-free)
    MyStack(const MyStack&);
    MyStack& operator=(const MyStack&);

public:
    // Ham khoi tao Ngan xep - Time: O(1), Space: O(1)
    MyStack() {
        topNode = nullptr;
        currentSize = 0;
    }

    // Ham huy giai phong bo nho - Time: O(N), Space: O(1)
    ~MyStack() {
        clear();
    }

    // Xoa toan bo phan tu trong Ngan xep - Time: O(N), Space: O(1)
    void clear() {
        while (!isEmpty()) {
            pop();
        }
    }

    // Kiem tra Ngan xep co rong khong - Time: O(1), Space: O(1)
    bool isEmpty() const {
        return topNode == nullptr;
    }

    // Lay so luong phan tu hien co trong Ngan xep - Time: O(1), Space: O(1)
    int size() const {
        return currentSize;
    }

    // Them phan tu vao dinh Ngan xep (Phuc vu chuc nang Undo) - Time: O(1), Space: O(1)
    void push(const T& item) {
        StackNode<T>* newNode = new StackNode<T>();
        newNode->data = item;
        newNode->next = topNode;
        topNode = newNode;
        currentSize++;
    }

    // Xoa phan tu o dinh Ngan xep - Time: O(1), Space: O(1)
    void pop() {
        if (isEmpty()) return;
        StackNode<T>* temp = topNode;
        topNode = topNode->next;
        delete temp;
        currentSize--;
    }

    // Lay du lieu o dinh Ngan xep ma khong xoa - Time: O(1), Space: O(1)
    template <typename Visitor>
    void forEach(Visitor visit) {
        for (StackNode<T>* p = topNode; p; p = p->next) visit(p->data);
    }

    T top() const {
        if (!isEmpty()) return topNode->data;
        return T();
    }
};

#endif // STACK_H
