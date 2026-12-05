#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
using namespace std;

// ---------- Counts how many nodes are alive (used as memory evidence) ----------
int liveNodes = 0;

// ---------- Linked stack: the TOP is the head of the list ----------
template <typename T>
struct Node {
    T     value;
    Node* next;
    Node(const T& v, Node* n) : value(v), next(n) { liveNodes++; }
    ~Node() { liveNodes--; }
};

template <typename T>
class LinkedStack {
    Node<T>* topNode;
    int      count;
public:
    LinkedStack() : topNode(nullptr), count(0) {}

    ~LinkedStack() {                       // free EVERY node
        while (topNode != nullptr) {
            Node<T>* old = topNode;
            topNode = topNode->next;
            delete old;
        }
    }
    LinkedStack(const LinkedStack&) = delete;             // no copying: stops a
    LinkedStack& operator=(const LinkedStack&) = delete;  // double delete

    void push(const T& x) {                // load a parcel: O(1)
        topNode = new Node<T>(x, topNode);
        count++;
    }
    void pop() {                           // unload a parcel: O(1)
        if (topNode == nullptr) throw underflow_error("boot is empty");
        Node<T>* old = topNode;
        topNode = topNode->next;
        delete old;
        count--;
    }
    const T& top() const {                 // look at the last parcel loaded: O(1)
        if (topNode == nullptr) throw underflow_error("boot is empty");
        return topNode->value;
    }
    int  size()  const { return count; }
    bool empty() const { return topNode == nullptr; }
};

// ---------- Circular buffer queue with a FIXED capacity ----------
template <typename T>
class CircularQueue {
    vector<T> buf;
    int cap, head, tail, count;            // head = front, tail = next free slot
public:
    CircularQueue(int capacity) : buf(capacity), cap(capacity), head(0), tail(0), count(0) {
        if (capacity <= 0) throw invalid_argument("capacity must be positive");
    }
    bool empty() const { return count == 0; }
    bool full()  const { return count == cap; }

    bool enqueue(const T& x) {             // join the line: O(1)
        if (full()) return false;          // bus is full: refuse
        buf[tail] = x;
        tail = (tail + 1) % cap;           // wrap around
        count++;
        return true;
    }
    void dequeue() {                       // board the bus: O(1)
        if (empty()) throw underflow_error("line is empty");
        head = (head + 1) % cap;
        count--;
    }
    const T& front() const {
        if (empty()) throw underflow_error("line is empty");
        return buf[head];
    }
    T at(int i) const { return buf[(head + i) % cap]; }   // i-th from the front
    int size()      const { return count; }
    int headIndex() const { return head; }
    int tailIndex() const { return tail; }
};

// ---------- Helpers for the trace and the tests ----------
string lineToString(const CircularQueue<string>& q) {
    string s;
    for (int i = 0; i < q.size(); i++) s += q.at(i) + " ";
    return s.empty() ? "(empty)" : s;
}
void showLine(const string& op, const CircularQueue<string>& q) {
    cout << op << " -> head=" << q.headIndex() << " tail=" << q.tailIndex()
         << " count=" << q.size() << "  line: " << lineToString(q) << "\n";
}
int passed = 0, failed = 0;
void check(const string& name, bool ok) {
    cout << (ok ? "PASS  " : "FAIL  ") << name << "\n";
    if (ok) passed++; else failed++;
}

int main() {
    // ===== The recorded trip: luggage boot =====
    cout << "--- Luggage boot (bottom to top shown by hand in the trace) ---\n";
    {
        LinkedStack<string> boot;
        boot.push("P1"); boot.push("P2"); boot.push("P3"); boot.push("P4");
        cout << "after 4 loads, top = " << boot.top() << ", size = " << boot.size() << "\n";
        cout << "unload -> removed " << boot.top() << "\n"; boot.pop();
        cout << "unload -> removed " << boot.top() << "\n"; boot.pop();
        boot.push("P5");
        cout << "load P5 -> top = " << boot.top() << ", size = " << boot.size() << "\n";
    }

    // ===== The recorded trip: boarding line (capacity 4) =====
    cout << "\n--- Boarding line, capacity 4 ---\n";
    {
        CircularQueue<string> line(4);
        line.enqueue("A"); showLine("join A", line);
        line.enqueue("B"); showLine("join B", line);
        line.enqueue("C"); showLine("join C", line);
        cout << "board: " << line.front() << "\n"; line.dequeue(); showLine("board", line);
        line.enqueue("D"); showLine("join D", line);
        line.enqueue("E"); showLine("join E", line);
        bool ok = line.enqueue("F");
        showLine(ok ? "join F" : "join F (REFUSED: line full)", line);
        cout << "board: " << line.front() << "\n"; line.dequeue(); showLine("board", line);
    }

    // ===== Tests =====
    cout << "\n--- Tests ---\n";

    // T1: LIFO order
    {
        LinkedStack<string> s;
        s.push("P1"); s.push("P2"); s.push("P3"); s.push("P4");
        s.pop(); s.pop(); s.push("P5");
        check("T1 LIFO: top is P5 and size is 3", s.top() == "P5" && s.size() == 3);
    }
    // T2: unload from an empty boot
    {
        LinkedStack<string> s;
        bool popThrew = false, topThrew = false;
        try { s.pop(); } catch (const underflow_error&) { popThrew = true; }
        try { s.top(); } catch (const underflow_error&) { topThrew = true; }
        check("T2 empty boot: pop and top both report an error", popThrew && topThrew && s.empty());
    }
    // T3: FIFO order
    {
        CircularQueue<string> q(4);
        q.enqueue("A"); q.enqueue("B"); q.enqueue("C");
        string first = q.front(); q.dequeue();
        check("T3 FIFO: A boards first, B is next", first == "A" && q.front() == "B");
    }
    // T4: joining a full line
    {
        CircularQueue<string> q(4);
        q.enqueue("A"); q.enqueue("B"); q.enqueue("C"); q.enqueue("D");
        bool accepted = q.enqueue("F");
        check("T4 full line: F refused, count stays 4", !accepted && q.full() && q.size() == 4);
    }
    // T5: wrap-around
    {
        CircularQueue<string> q(4);
        q.enqueue("A"); q.enqueue("B"); q.enqueue("C"); q.dequeue();   // head=1, tail=3
        q.enqueue("D");                                                // tail wraps to 0
        check("T5 wrap-around: tail goes 3 -> 0", q.tailIndex() == 0 && q.headIndex() == 1);
        q.enqueue("E");                                                // tail=1, full
        check("T5b order kept across the wrap: B C D E", lineToString(q) == "B C D E ");
    }
    // T6: board from an empty line
    {
        CircularQueue<string> q(4);
        bool threw = false;
        try { q.dequeue(); } catch (const underflow_error&) { threw = true; }
        check("T6 empty line: dequeue reports an error", threw && q.empty());
    }
    // T7: line can be refilled after boarding
    {
        CircularQueue<string> q(2);
        q.enqueue("A"); q.enqueue("B");
        q.dequeue();
        check("T7 space reused after a board", q.enqueue("C") && lineToString(q) == "B C ");
    }

    // T8: memory - every node is freed
    {
        LinkedStack<int> s;
        for (int i = 0; i < 1000; i++) s.push(i);
        cout << "      nodes alive while stack holds 1000 items: " << liveNodes << "\n";
    }                                                  // destructor runs here
    cout << "      nodes alive after the stack is destroyed: " << liveNodes << "\n";
    check("T8 memory: live nodes back to 0 after destructor", liveNodes == 0);

    cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed;
}