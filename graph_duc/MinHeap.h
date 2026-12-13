#ifndef MIN_HEAP_H
#define MIN_HEAP_H

// ============================================================================
// MinHeap.h - Muc 3.2.3: Hang doi uu tien toi thieu (Min-Heap) tu cai dat
// Bieu dien cay nhi phan hoan chinh bang mang tinh (khong dung std::priority_queue).
// Du suc chua cho quy mo toi da V = 1.000 san bay, E = 5.000 tuyen bay (Lazy Deletion).
// ============================================================================

const int MAX_HEAP_SIZE = 10005;

// Mot phan tu trong Min-Heap phuc vu thuat toan Dijkstra
struct HeapNode {
    int vertexIndex;    // Chi so dinh (san bay) trong do thi
    double distance;    // Tong chi phi (gia ve) tam thoi tu dinh nguon den dinh nay
};

class MinHeap {
private:
    HeapNode heapArray[MAX_HEAP_SIZE];  // Mang bieu dien cay nhi phan hoan chinh
    int currentSize;                    // So luong phan tu hien tai trong Heap

    // Hoan doi hai phan tu. Time: O(1), Space: O(1)
    void swapNodes(HeapNode& a, HeapNode& b) {
        HeapNode temp = a;
        a = b;
        b = temp;
    }

    // Vun dong tu duoi len sau khi them phan tu moi. Time: O(log N), Space: O(1)
    void heapifyUp(int index) {
        while (index > 0) {
            int parentIndex = (index - 1) / 2;
            if (heapArray[index].distance < heapArray[parentIndex].distance) {
                swapNodes(heapArray[index], heapArray[parentIndex]);
                index = parentIndex;
            } else {
                break;
            }
        }
    }

    // Vun dong tu tren xuong sau khi rut phan tu goc. Time: O(log N), Space: O(1)
    void heapifyDown(int index) {
        while (true) {
            int leftChild = 2 * index + 1;
            int rightChild = 2 * index + 2;
            int smallest = index;

            if (leftChild < currentSize && heapArray[leftChild].distance < heapArray[smallest].distance) {
                smallest = leftChild;
            }
            if (rightChild < currentSize && heapArray[rightChild].distance < heapArray[smallest].distance) {
                smallest = rightChild;
            }

            if (smallest != index) {
                swapNodes(heapArray[index], heapArray[smallest]);
                index = smallest;
            } else {
                break;
            }
        }
    }

public:
    // Khoi tao Min-Heap rong. Time: O(1), Space: O(1)
    MinHeap() {
        currentSize = 0;
    }

    // Kiem tra Heap co rong hay khong. Time: O(1), Space: O(1)
    bool isEmpty() const {
        return currentSize == 0;
    }

    // Lay so luong phan tu hien co. Time: O(1), Space: O(1)
    int size() const {
        return currentSize;
    }

    // Them cap (dinh, chi phi) vao Min-Heap. Time: O(log N), Space: O(1)
    bool push(int vertexIndex, double distance) {
        if (currentSize >= MAX_HEAP_SIZE) {
            return false;
        }
        heapArray[currentSize].vertexIndex = vertexIndex;
        heapArray[currentSize].distance = distance;
        heapifyUp(currentSize);
        currentSize++;
        return true;
    }

    // Lay phan tu co chi phi nho nhat (goc) ra khoi Min-Heap. Time: O(log N), Space: O(1)
    HeapNode pop() {
        if (isEmpty()) {
            HeapNode emptyNode;
            emptyNode.vertexIndex = -1;
            emptyNode.distance = -1.0;
            return emptyNode;
        }

        HeapNode minNode = heapArray[0];
        currentSize--;
        if (currentSize > 0) {
            heapArray[0] = heapArray[currentSize];
            heapifyDown(0);
        }
        return minNode;
    }

    // Xem phan tu nho nhat o dinh Heap ma khong xoa. Time: O(1), Space: O(1)
    HeapNode peek() const {
        if (isEmpty()) {
            HeapNode emptyNode;
            emptyNode.vertexIndex = -1;
            emptyNode.distance = -1.0;
            return emptyNode;
        }
        return heapArray[0];
    }
};

#endif // MIN_HEAP_H
