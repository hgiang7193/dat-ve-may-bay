#ifndef PRIORITYQUEUE_H
#define PRIORITYQUEUE_H

template <typename T>
struct PQNode {
    T data;
    PQNode* next;
};

template <typename T>
class MyPriorityQueue {
private:
    PQNode<T>* front;
public:
    // Hàm khởi tạo Hàng đợi ưu tiên - Độ phức tạp: O(1)
    MyPriorityQueue() { 
        front = nullptr; 
    }

    // Hàm hủy để tự động giải phóng bộ nhớ khi kết thúc - Độ phức tạp: O(N)
    ~MyPriorityQueue() {
        while (!isEmpty()) {
            dequeue();
        }
    }

    // Kiểm tra hàng đợi có trống không - Độ phức tạp: O(1)
    bool isEmpty() { 
        return front == nullptr; 
    }

    // Thêm hành khách vào hàng đợi dựa trên độ ưu tiên VIP - Độ phức tạp: O(N)
    // (Trong trường hợp xấu nhất phải duyệt qua toàn bộ danh sách chờ để tìm vị trí cắt đuôi khách VIP)
    void enqueue(T item) {
        PQNode<T>* newNode = new PQNode<T>({item, nullptr});
        
        // Nếu hàng đợi rỗng hoặc người mới là VIP trong khi người đầu hàng hiện tại là khách thường
        if (front == nullptr || (!front->data.laKhachVIP && item.laKhachVIP)) {
            newNode->next = front;
            front = newNode;
            return;
        }

        // Duyệt tìm vị trí thích hợp (đứng sau tất cả các khách VIP khác và đứng trước khách thường)
        PQNode<T>* temp = front;
        while (temp->next != nullptr && !(temp->next->data.laKhachVIP == false && item.laKhachVIP)) {
            temp = temp->next;
        }
        newNode->next = temp->next;
        temp->next = newNode;
    }

    // Lấy phần tử ở đầu hàng đợi ra (Người được cấp ghế trước) - Độ phức tạp: O(1)
    void dequeue() {
        if (isEmpty()) return;
        PQNode<T>* temp = front;
        front = front->next;
        delete temp;
    }

    // Xem thông tin phần tử ở đầu hàng đợi ưu tiên - Độ phức tạp: O(1)
    T getFront() { 
        if (!isEmpty()) return front->data; 
        return T(); 
    }
};

#endif
