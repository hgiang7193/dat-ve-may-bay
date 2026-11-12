#ifndef QUEUE_H
#define QUEUE_H

template <typename T>
struct QueueNode {
    T data;
    QueueNode* next;
};

// Cấu trúc Hàng đợi thông thường (Dành cho việc xếp hàng mua vé thông thường)
template <typename T>
class MyQueue {
private:
    QueueNode<T>* front;
    QueueNode<T>* rear;
public:
    // Hàm khởi tạo Hàng đợi - Độ phức tạp: O(1)
    MyQueue() { 
        front = rear = nullptr; 
    }

    // Hàm hủy để tự động giải phóng bộ nhớ khi tắt chương trình - Độ phức tạp: O(N)
    ~MyQueue() {
        while (!isEmpty()) {
            dequeue();
        }
    }

    // Kiểm tra hàng đợi có rỗng không - Độ phức tạp: O(1)
    bool isEmpty() { 
        return front == nullptr; 
    }

    // Thêm phần tử vào cuối hàng đợi (Xếp hàng) - Độ phức tạp: O(1)
    void enqueue(T item) {
        QueueNode<T>* newNode = new QueueNode<T>({item, nullptr});
        if (rear == nullptr) {
            front = rear = newNode;
            return;
        }
        rear->next = newNode;
        rear = newNode;
    }

    // Xóa phần tử ở đầu hàng đợi (Rời hàng) - Độ phức tạp: O(1)
    void dequeue() {
        if (isEmpty()) return;
        QueueNode<T>* temp = front;
        front = front->next;
        if (front == nullptr) rear = nullptr;
        delete temp;
    }

    // Lấy dữ liệu của phần tử ở đầu hàng đợi - Độ phức tạp: O(1)
    T getFront() { 
        if (!isEmpty()) return front->data; 
        return T(); 
    }
};

#endif
