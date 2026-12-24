# 41443129

作業三：環狀鏈結串列多項式

班級：資工二甲
學號：41443129

## 解題說明

### 題目與輸入格式

這題也是做多項式，不過這次要改用環狀鏈結串列來存。我先把節點和串列做好，再用它們完成輸入、輸出、複製、加減乘和代入計算。每一項包含係數與指數。係數可輸入小數，指數使用整數。

輸入時先給項數，後面每兩個數字是一組係數和指數。例如 `3 2 2 -1 1 5 0` 是 2x^2 - x + 5。輸出也照這個格式，不另外印成算式。如果某一項合併後變成零，印出的項數也要減少。

程式用到四個類別：

1. `ChainNode<T>` 放一項資料，還有下一個節點的位置。
2. `Chain<T>` 負責建立串列、插入和刪除節點。
3. `ChainIterator<T>` 用來走訪串列。
4. `Polynomial<T>` 用串列做多項式運算。

### 串列的存法

以 2x^2 - x + 5 為例，串列概念如下：

```text
header -> (2, 2) -> (-1, 1) -> (5, 0) -> header
```

每個括號內是「係數、指數」。最後一個節點接回表頭，就是環狀串列。如果沒有任何項目，表頭會指向自己。程式用 `length` 記項數，輸出時會用到。

`ChainIterator` 從第一個資料節點開始往後走，碰到表頭就停止。複製、運算和輸出都會用它來讀每一項。

支援前置與後置遞增、相等與不等比較。迭代器相減時，從右側節點沿連結向前走到左側節點，回傳走過的步數。若繞回起點仍找不到目標，就視為兩者不屬於同一串列。

依《作業三說明》第 10 至 16 頁使用 Available List。單一節點移除後先放回回收串列。清空多項式時，會用尾指標把整串資料節點接到回收串列前面，再讓表頭指回自己。下一次插入會先重用回收的節點，沒有可重用的節點時才配置新節點。程式結束時釋放回收串列。

### 各功能的做法

#### 新增項目 AddTerm

`AddTerm` 會從前面找新項目該放的位置，讓指數維持由大到小。如果找到相同指數，就把係數加在一起；加完是零就刪除那一項。原本係數就是零的項目不用存。

例如 `(2, 2)` 再加入 `(3, 2)`，會變成 `(5, 2)`；如果加入的是 `(-2, 2)`，這一項就會消掉。加減乘都用 `AddTerm` 放入結果，才不會每個函式都重寫合併的部分。

#### 輸入與輸出

`operator>>` 先讀項數，再把每一組係數和指數交給 `AddTerm`。所以輸入裡有重複指數時也能合併。如果輸入的數字不完整，主程式就會結束。

`operator<<` 先印項數，再依序印出每項的係數和指數。零多項式就只印 `0`。

#### 複製、指定與解構

複製多項式時，要讓新物件有自己的節點，所以 `Chain` 會重新建表頭，再把原本的項目一個一個放進去。指定運算會先清掉舊資料再複製；若是指定給自己，就直接略過。物件結束使用時，節點會回到 Available List。

如果只複製表頭的位置，兩個物件就會共用同一串節點。之後其中一個刪掉節點，另一個也會受到影響。

#### 加法、減法、乘法

加法先複製 A，再把 B 的各項加進結果。減法也是這樣做，只是先把 B 的係數改成相反數。

乘法用兩層迴圈，讓 A 的每一項都跟 B 的每一項相乘。新項目的係數是兩邊係數相乘，指數是兩邊指數相加，再用 `AddTerm` 放進結果。

#### 代入求值

`Evaluate(x)` 會把 x 代入每一項，用 `pow` 算次方，再把算出的值加起來。

## 程式實作

### 完整程式碼

原始檔：[main.cpp](src/main.cpp)

```cpp
#include <cmath>
#include <cstddef>
#include <iostream>
#include <stdexcept>
using namespace std;

struct Term {
    double coef;
    int exp;

    Term(double c = 0, int e = 0) : coef(c), exp(e) {}
};

template <class T>
class ChainNode {
public:
    T data;
    ChainNode<T>* link;

    ChainNode(const T& value = T(), ChainNode<T>* next = nullptr)
        : data(value), link(next) {}
};

template <class T>
class ChainIterator {
private:
    ChainNode<T>* current;

public:
    ChainIterator(ChainNode<T>* node = nullptr) : current(node) {}

    T& operator*() const { return current->data; }
    T* operator->() const { return &current->data; }

    ChainIterator& operator++() {
        current = current->link;
        return *this;
    }

    ChainIterator operator++(int) {
        ChainIterator previous = *this;
        ++(*this);
        return previous;
    }

    bool operator==(const ChainIterator& other) const {
        return current == other.current;
    }

    bool operator!=(const ChainIterator& other) const {
        return !(*this == other);
    }

    std::ptrdiff_t operator-(const ChainIterator& other) const {
        if (*this == other) {
            return 0;
        }

        ChainNode<T>* node = other.current;
        std::ptrdiff_t steps = 0;
        while (node != nullptr) {
            node = node->link;
            ++steps;
            if (node == current) {
                return steps;
            }
            if (node == other.current) {
                break;
            }
        }
        throw std::out_of_range("Iterators are not in the same chain");
    }
};

template <class T>
class Chain {
private:
    ChainNode<T>* header;
    ChainNode<T>* tail;
    int length;
    static ChainNode<T>* available;

    static ChainNode<T>* GetNode(const T& value = T(), ChainNode<T>* next = nullptr) {
        if (available == nullptr)
            return new ChainNode<T>(value, next);

        ChainNode<T>* node = available;
        available = available->link;
        node->data = value;
        node->link = next;
        return node;
    }

    static void ReturnNode(ChainNode<T>* node) {
        node->link = available;
        available = node;
    }

public:
    typedef ChainIterator<T> iterator;

    Chain() {
        header = GetNode();
        header->link = header;
        tail = header;
        length = 0;
    }

    Chain(const Chain& other) : Chain() {
        for (iterator it = other.Begin(); it != other.End(); ++it) {
            InsertAfter(tail, *it);
        }
    }

    Chain& operator=(const Chain& other) {
        if (this != &other) {
            Clear();
            for (iterator it = other.Begin(); it != other.End(); ++it) {
                InsertAfter(tail, *it);
            }
        }
        return *this;
    }

    ~Chain() {
        Clear();
        ReturnNode(header);
    }

    void Clear() {
        if (tail == header)
            return;

        tail->link = available;
        available = header->link;
        header->link = header;
        tail = header;
        length = 0;
    }

    void InsertAfter(ChainNode<T>* previous, const T& value) {
        ChainNode<T>* inserted = GetNode(value, previous->link);
        previous->link = inserted;
        if (previous == tail)
            tail = inserted;
        length++;
    }

    void EraseAfter(ChainNode<T>* previous) {
        ChainNode<T>* removed = previous->link;
        if (removed == header)
            return;
        previous->link = removed->link;
        if (removed == tail)
            tail = previous;
        ReturnNode(removed);
        length--;
    }

    static void FreeAvailable() {
        while (available != nullptr) {
            ChainNode<T>* node = available;
            available = available->link;
            delete node;
        }
    }

    int Size() const { return length; }
    ChainNode<T>* Header() const { return header; }
    iterator Begin() const { return iterator(header->link); }
    iterator End() const { return iterator(header); }
};

template <class T>
ChainNode<T>* Chain<T>::available = nullptr;

template <class T>
class Polynomial {
private:
    Chain<T> terms;

public:
    Polynomial() {}

    Polynomial(const Polynomial& other) : terms(other.terms) {}

    const Polynomial& operator=(const Polynomial& other) {
        if (this != &other)
            terms = other.terms;
        return *this;
    }

    ~Polynomial() {
        terms.Clear();
    }

    void AddTerm(double coef, int exp) {
        if (coef == 0)
            return;

        ChainNode<T>* header = terms.Header();
        ChainNode<T>* previous = header;
        ChainNode<T>* current = header->link;

        while (current != header && current->data.exp > exp) {
            previous = current;
            current = current->link;
        }

        if (current != header && current->data.exp == exp) {
            current->data.coef += coef;
            if (current->data.coef == 0)
                terms.EraseAfter(previous);
        } else {
            terms.InsertAfter(previous, T(coef, exp));
        }
    }

    Polynomial operator+(const Polynomial& other) const {
        Polynomial result(*this);
        for (typename Chain<T>::iterator it = other.terms.Begin();
             it != other.terms.End(); ++it)
            result.AddTerm(it->coef, it->exp);
        return result;
    }

    Polynomial operator-(const Polynomial& other) const {
        Polynomial result(*this);
        for (typename Chain<T>::iterator it = other.terms.Begin();
             it != other.terms.End(); ++it)
            result.AddTerm(-it->coef, it->exp);
        return result;
    }

    Polynomial operator*(const Polynomial& other) const {
        Polynomial result;
        for (typename Chain<T>::iterator a = terms.Begin(); a != terms.End(); ++a) {
            for (typename Chain<T>::iterator b = other.terms.Begin();
                 b != other.terms.End(); ++b)
                result.AddTerm(a->coef * b->coef, a->exp + b->exp);
        }
        return result;
    }

    double Evaluate(double x) const {
        double value = 0;
        for (typename Chain<T>::iterator it = terms.Begin();
             it != terms.End(); ++it)
            value += it->coef * pow(x, it->exp);
        return value;
    }

    double operator()(double x) const {
        return Evaluate(x);
    }

    friend istream& operator>>(istream& in, Polynomial& p) {
        int count;
        if (!(in >> count))
            return in;

        p.terms.Clear();
        for (int i = 0; i < count; i++) {
            double coef;
            int exp;
            if (!(in >> coef >> exp))
                return in;
            p.AddTerm(coef, exp);
        }
        return in;
    }

    friend ostream& operator<<(ostream& out, const Polynomial& p) {
        out << p.terms.Size();
        for (typename Chain<T>::iterator it = p.terms.Begin();
             it != p.terms.End(); ++it)
            out << ' ' << it->coef << ' ' << it->exp;
        return out;
    }
};

int Run() {
    Polynomial<Term> a, b;

    cout << "Enter A: ";
    if (!(cin >> a))
        return 1;

    cout << "Enter B: ";
    if (!(cin >> b))
        return 1;

    Polynomial<Term> copy(a);
    Polynomial<Term> assigned;
    assigned = b;

    cout << "A = " << a << '\n';
    cout << "B = " << b << '\n';
    cout << "Copy of A = " << copy << '\n';
    cout << "Assigned B = " << assigned << '\n';
    cout << "A + B = " << a + b << '\n';
    cout << "A - B = " << a - b << '\n';
    cout << "A * B = " << a * b << '\n';

    double x;
    cout << "Enter x: ";
    if (!(cin >> x))
        return 1;

    cout << "A(" << x << ") = " << a(x) << '\n';
    cout << "B(" << x << ") = " << b(x) << '\n';
    return 0;
}

int main() {
    int result = Run();
    Chain<Term>::FreeAvailable();
    return result;
}
```

### 編譯與執行

在 PowerShell 進入 `homework3` 資料夾後執行：

```powershell
g++ -std=c++17 src/main.cpp -o homework3.exe
.\homework3.exe
```

程式會依序讀入 A、B 和 x。輸入 A、B 時要先打項數，後面接係數和指數。

## 測試與驗證

### 一般運算

輸入：

```text
A: 3 2 2 -1 1 5 0
B: 2 1 1 3 0
x: 2
```

A 是 2x^2 - x + 5，B 是 x + 3。複製的 A 和指定後的 B 都跟原本相同。運算結果如下：

```text
A + B = 2 2 2 8 0
A - B = 3 2 2 -2 1 2 0
A * B = 4 2 3 5 2 2 1 15 0
A(2) = 11
B(2) = 5
```

A + B 的一次項是 -1 + 1 = 0，所以輸出剩兩項。乘法結果是 2x^3 + 5x^2 + 2x + 15，代入 x = 2 算起來也對。

### 零多項式

A、B 都輸入 `0`，x 輸入 `-2`。A、B、加法、減法和乘法的輸出都是 `0`，代入 x 後也都是 0。

### 係數抵銷

A 輸入 `2 3 2 4 0`，B 輸入 `2 -3 2 -4 0`。結果是 `A + B = 0`、`A - B = 2 6 2 8 0`。我用這組檢查整個多項式相消後，項數有沒有變成零。

### 重複指數與不同順序

A 輸入 `4 2 1 3 3 -2 1 5 0`，B 輸入 `1 1 2`。A 裡面的 `2x` 和 `-2x` 會抵銷，最後印出 `A = 2 3 3 5 0`。輸入的順序雖然不是照指數排，輸出還是由大到小。

### 12 月 3 日介面與小數測試

檢查迭代器相等、不等、前後置遞增、同串列距離和不同串列的處理。另測試多項式整串節點回收、回收後重新插入、尾節點刪除、小數係數及 103 組加減乘與代入案例。

## 效能分析

如果 A 有 n 項、B 有 m 項，加法和減法都要把 B 的項目逐一放到結果裡。放入一項時，可能要從串列前面找到後面。乘法要先做 n × m 次相乘，每次產生的新項目還要找位置，所以項數多的時候會比加減慢。Available List 能重複使用節點，但找位置的時間仍然要花。

## 申論及開發報告

這題最需要注意的是節點連接和同次方的處理。如果刪掉一項卻沒有把前後節點接好，後面的資料就走不到。我把插入、合併和刪除零係數放在 `AddTerm`，加減乘直接用它，程式比較容易看。這個方法寫起來比較直覺，不過每次加一項都要找位置，速度不是最快的。
