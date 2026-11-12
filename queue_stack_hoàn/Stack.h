#ifndef STACK_H
#define STACK_H

template <typename T>
struct StackNode {
    T data;
    StackNode* next;
};

template <typename T>
class MyStack {
private:
    StackNode<T>* topNode;
public:
    // Hàm khởi tạo Ngăn xếp - Độ phức tạp: O(1)
    MyStack() { 
        topNode = nullptr; 
    }
    
    // Hàm hủy để giải phóng bộ nhớ khi tắt chương trình - Độ phức tạp: O(N)
    ~MyStack() {
        while (!isEmpty()) {
            pop();
        }
    }

    // Kiểm tra Ngăn xếp có rỗng không - Độ phức tạp: O(1)
    bool isEmpty() { 
        return topNode == nullptr; 
    }

    // Thêm hành động vào đỉnh Ngăn xếp (Phục vụ Undo) - Độ phức tạp: O(1)
    void push(T item) {
        StackNode<T>* newNode = new StackNode<T>();
        newNode->data = item;
        newNode->next = topNode;
        topNode = newNode;
    }

    // Xóa phần tử ở đỉnh Ngăn xếp - Độ phức tạp: O(1)
    void pop() {
        if (isEmpty()) return;
        StackNode<T>* temp = topNode;
        topNode = topNode->next;
        delete temp;
    }

    // Lấy dữ liệu ở đỉnh Ngăn xếp - Độ phức tạp: O(1)
    T top() {
        if (!isEmpty()) return topNode->data;
        return T(); 
    }
};

#endif
