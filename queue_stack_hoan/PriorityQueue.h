#ifndef PRIORITYQUEUE_H
#define PRIORITYQUEUE_H

template <typename T>
struct PQNode {
    T data;
    PQNode<T>* next;
};

// Cau truc Hang doi uu tien (Danh sach lien ket co sap xep theo ham so sanh uu tien)
// higherPriority(a, b) tra ve true neu a co do uu tien CAO HON b.
template <typename T>
class MyPriorityQueue {
public:
    typedef bool (*PriorityCompare)(const T& a, const T& b);

private:
    PQNode<T>* front;
    int currentSize;
    PriorityCompare higherPriority;

    // Cam copy nong de tranh loi giai phong bo nho 2 lan (double-free)
    MyPriorityQueue(const MyPriorityQueue&);
    MyPriorityQueue& operator=(const MyPriorityQueue&);

public:
    // Ham khoi tao Hang doi uu tien - Time: O(1), Space: O(1)
    explicit MyPriorityQueue(PriorityCompare cmp = nullptr) {
        front = nullptr;
        currentSize = 0;
        higherPriority = cmp;
    }

    // Ham huy tu dong giai phong bo nho - Time: O(N), Space: O(1)
    ~MyPriorityQueue() {
        clear();
    }

    // Xoa toan bo phan tu - Time: O(N), Space: O(1)
    void clear() {
        while (!isEmpty()) {
            dequeue();
        }
    }

    // Kiem tra hang doi co rong khong - Time: O(1), Space: O(1)
    bool isEmpty() const {
        return front == nullptr;
    }

    // Lay so luong phan tu hien co - Time: O(1), Space: O(1)
    int size() const {
        return currentSize;
    }

    // Them phan tu vao hang doi theo do uu tien (on dinh: bang uu tien thi dung sau)
    // Time: O(N) trong truong hop xau nhat, Space: O(1)
    void enqueue(const T& item) {
        PQNode<T>* newNode = new PQNode<T>();
        newNode->data = item;
        newNode->next = nullptr;

        if (front == nullptr ||
            (higherPriority != nullptr && higherPriority(item, front->data))) {
            newNode->next = front;
            front = newNode;
            currentSize++;
            return;
        }

        PQNode<T>* temp = front;
        while (temp->next != nullptr &&
               (higherPriority == nullptr || !higherPriority(item, temp->next->data))) {
            temp = temp->next;
        }
        newNode->next = temp->next;
        temp->next = newNode;
        currentSize++;
    }

    // Xoa phan tu o dau hang doi uu tien - Time: O(1), Space: O(1)
    void dequeue() {
        if (isEmpty()) return;
        PQNode<T>* temp = front;
        front = front->next;
        delete temp;
        currentSize--;
    }

    // Xem thong tin phan tu o dau hang doi uu tien - Time: O(1), Space: O(1)
    // O(n), copy in service order without removing entries.
    int toArray(T* out) const {
        int i = 0;
        for (const PQNode<T>* p = front; p; p = p->next) out[i++] = p->data;
        return i;
    }

    template <typename Predicate>
    int findPosition(Predicate matches) const {
        int rank = 1;
        for (const PQNode<T>* p = front; p; p = p->next, ++rank)
            if (matches(p->data)) return rank;
        return 0;
    }

    T getFront() const {
        if (!isEmpty()) return front->data;
        return T();
    }
};

#endif // PRIORITYQUEUE_H
