# 41443129

作業四：鏈結串列稀疏矩陣

班級：資工二甲
學號：41443129

## 解題說明

### 資料結構

依第 8 題要求，使用本節的稀疏矩陣鏈結表示法，完成第 6 題 (a)～(i) 的函式。矩陣只儲存非零項，每一項用同一個節點連接列串列與行串列。

- `Triple`：儲存 `row`、`col`、`value`。
- `MatrixNode`：`right` 指向同列的下一項，`down` 指向同行的下一項。`head` 區分表頭與資料節點；表頭使用 `next`，資料節點使用 `triple`。
- `Matrix`：總表頭 `headnode` 記錄尺寸與非零項數；列行表頭共有 `max(rows,cols)` 個，並以 `next` 串成環。
- `headers` 存表頭位置；`rowLast`、`colLast` 分別存列尾與行尾，方便依序接入節點。這三個陣列只存指標，矩陣資料仍由環狀鏈結串列保存。

例如矩陣：

```text
1 0 2
0 3 0
```

其第 0 列為 `H0 -> (0,0,1) -> (0,2,2) -> H0`，第 2 行為 `H2 -> (0,2,2) -> H2`。節點 `(0,2,2)` 同時位於這兩條串列中。

### 輸入與輸出

從鍵盤依序輸入 A、B。每個矩陣的首行為 `rows cols terms`，接著輸入 `terms` 筆 `row col value`。座標從 0 開始，先依列索引排序，同一列再依欄索引排序。程式讀滿指定筆數後，接著讀下一個矩陣或選單。

選單 1、2、3 分別執行加、減、乘，4 可選擇轉置 A 或 B，5 顯示 A 和 B，0 離開。畫面透過 `PrintDense()` 顯示完整矩陣，沒有存節點的位置補 0。`operator<<` 仍可輸出三元組，首行包含非零項數。

### 各函式的做法

1. `GetNode`：Available List 有節點就取出重用，沒有才使用 `new`。`ReturnNode` 把節點接回 Available List 的開頭。
2. `Create`：建立總表頭、列行表頭及尾端指標。空列與空行的表頭指向自己，表頭之間以 `next` 相連。
3. `Append`：使用 `rowLast[row]` 接上 right，再使用 `colLast[col]` 接上 down。每次插入後都直接接回表頭，不需要另外封環。
4. 複製建構子：建立自己的表頭，再逐列複製所有非零項，兩個矩陣不共用資料節點。
5. 指派運算子：先排除自我指派，清除原內容後重新建立並複製。宣告使用 `const Matrix& operator=(const Matrix& a)`；因為指派會修改自身，所以移除題目宣告尾端的 `const`。
6. 解構子：沿 right 方向把資料節點歸還 Available List，再歸還表頭及刪除指標陣列。同一節點不沿 down 再回收一次。`matrixCount` 記錄仍存在的矩陣數量，最後一個矩陣解構時釋放 Available List。
7. 加減法：同時走訪兩條已排序的列串列，位置較前的先放入結果；位置相同才做加減，結果為零不存入。
8. 乘法：A 的一列與 B 的一行進行內積，A 的 col 與 B 的 row 相同時才相乘，累加後放入結果。
9. `Transpose`：沿原矩陣各行走訪，交換 row、col 後接到新矩陣，因此新矩陣仍維持排序。

## 程式實作

原始檔：[main.cpp](src/main.cpp)

```cpp
#include <iostream>
#include <sstream>
#include <string>
#include <climits>
using namespace std;

struct Triple {
    int row;
    int col;
    int value;
};

class Matrix;

class MatrixNode {
    friend class Matrix;
    friend ostream& operator<<(ostream&, const Matrix&);
    friend void PrintDense(ostream&, const Matrix&);
private:
    MatrixNode* right;
    MatrixNode* down;
    bool head;
    union {
        MatrixNode* next;
        Triple triple;
    };
};

class Matrix {
    friend istream& operator>>(istream&, Matrix&);
    friend ostream& operator<<(ostream&, const Matrix&);
    friend void PrintDense(ostream&, const Matrix&);
private:
    MatrixNode* headnode;
    MatrixNode** headers;
    MatrixNode** rowLast;
    MatrixNode** colLast;
    int headerCount;
    static MatrixNode* available;
    static int matrixCount;

    static MatrixNode* GetNode(bool head, int row = 0, int col = 0, int value = 0) {
        MatrixNode* p;
        if (available == nullptr) {
            p = new MatrixNode;
        } else {
            p = available;
            available = available->right;
        }
        p->head = head;
        p->right = p;
        p->down = p;
        if (head) {
            p->next = p;
        } else {
            p->triple.row = row;
            p->triple.col = col;
            p->triple.value = value;
        }
        return p;
    }

    static void ReturnNode(MatrixNode* p) {
        p->right = available;
        available = p;
    }

    static void DeleteAvailable() {
        while (available != nullptr) {
            MatrixNode* p = available;
            available = available->right;
            delete p;
        }
    }

    static int IntValue(long long value) {
        if (value < INT_MIN || value > INT_MAX) {
            throw "Integer result is out of range";
        }
        return static_cast<int>(value);
    }

    void Create(int rows, int cols) {
        headerCount = rows > cols ? rows : cols;
        headnode = GetNode(false, rows, cols, 0);
        headers = new MatrixNode*[headerCount];
        rowLast = new MatrixNode*[headerCount];
        colLast = new MatrixNode*[headerCount];
        for (int i = 0; i < headerCount; i++) {
            headers[i] = GetNode(true);
            rowLast[i] = headers[i];
            colLast[i] = headers[i];
        }
        for (int i = 0; i < headerCount; i++) {
            if (i + 1 < headerCount) {
                headers[i]->next = headers[i + 1];
            } else {
                headers[i]->next = headnode;
            }
        }
        if (headerCount == 0) {
            headnode->right = headnode;
        } else {
            headnode->right = headers[0];
        }
    }

    void Clear() {
        for (int row = 0; row < Rows(); row++) {
            MatrixNode* p = headers[row]->right;
            while (p != headers[row]) {
                MatrixNode* next = p->right;
                ReturnNode(p);
                p = next;
            }
        }
        for (int i = 0; i < headerCount; i++) {
            ReturnNode(headers[i]);
        }
        ReturnNode(headnode);
        delete[] headers;
        delete[] rowLast;
        delete[] colLast;
    }

    void Append(int row, int col, int value) {
        if (value == 0) {
            return;
        }
        MatrixNode* p = GetNode(false, row, col, value);
        rowLast[row]->right = p;
        p->right = headers[row];
        rowLast[row] = p;
        colLast[col]->down = p;
        p->down = headers[col];
        colLast[col] = p;
        headnode->triple.value++;
    }

    void CopyTerms(const Matrix& a) {
        for (int row = 0; row < a.Rows(); row++) {
            MatrixNode* p = a.headers[row]->right;
            while (p != a.headers[row]) {
                Append(row, p->triple.col, p->triple.value);
                p = p->right;
            }
        }
    }

    Matrix AddSubtract(const Matrix& b, int sign) const {
        if (Rows() != b.Rows() || Cols() != b.Cols()) {
            throw "Addition and subtraction need equal dimensions";
        }
        Matrix result(Rows(), Cols());
        for (int row = 0; row < Rows(); row++) {
            MatrixNode* p = headers[row]->right;
            MatrixNode* q = b.headers[row]->right;
            while (p != headers[row] || q != b.headers[row]) {
                if (q == b.headers[row] ||
                    (p != headers[row] && p->triple.col < q->triple.col)) {
                    result.Append(row, p->triple.col, p->triple.value);
                    p = p->right;
                } else if (p == headers[row] || q->triple.col < p->triple.col) {
                    int value = IntValue(1LL * sign * q->triple.value);
                    result.Append(row, q->triple.col, value);
                    q = q->right;
                } else {
                    int value = IntValue(p->triple.value + 1LL * sign * q->triple.value);
                    result.Append(row, p->triple.col, value);
                    p = p->right;
                    q = q->right;
                }
            }
        }
        return result;
    }

public:
    Matrix(int rows = 0, int cols = 0) {
        if (rows < 0 || cols < 0) {
            throw "Negative matrix dimensions";
        }
        Create(rows, cols);
        matrixCount++;
    }

    Matrix(const Matrix& a) {
        Create(a.Rows(), a.Cols());
        CopyTerms(a);
        matrixCount++;
    }

    const Matrix& operator=(const Matrix& a) {
        if (this != &a) {
            Clear();
            Create(a.Rows(), a.Cols());
            CopyTerms(a);
        }
        return *this;
    }

    ~Matrix() {
        Clear();
        matrixCount--;
        if (matrixCount == 0) {
            DeleteAvailable();
        }
    }

    int Rows() const {
        return headnode->triple.row;
    }

    int Cols() const {
        return headnode->triple.col;
    }

    Matrix operator+(const Matrix& b) const {
        return AddSubtract(b, 1);
    }

    Matrix operator-(const Matrix& b) const {
        return AddSubtract(b, -1);
    }

    Matrix operator*(const Matrix& b) const {
        if (Cols() != b.Rows()) {
            throw "Multiplication dimensions do not match";
        }
        Matrix result(Rows(), b.Cols());
        for (int row = 0; row < Rows(); row++) {
            if (headers[row]->right == headers[row]) {
                continue;
            }
            for (int col = 0; col < b.Cols(); col++) {
                MatrixNode* p = headers[row]->right;
                MatrixNode* q = b.headers[col]->down;
                int sum = 0;
                while (p != headers[row] && q != b.headers[col]) {
                    if (p->triple.col < q->triple.row) {
                        p = p->right;
                    } else if (p->triple.col > q->triple.row) {
                        q = q->down;
                    } else {
                        sum = IntValue(sum + 1LL * p->triple.value * q->triple.value);
                        p = p->right;
                        q = q->down;
                    }
                }
                result.Append(row, col, sum);
            }
        }
        return result;
    }

    Matrix Transpose() const {
        Matrix result(Cols(), Rows());
        for (int col = 0; col < Cols(); col++) {
            MatrixNode* p = headers[col]->down;
            while (p != headers[col]) {
                result.Append(col, p->triple.row, p->triple.value);
                p = p->down;
            }
        }
        return result;
    }
};

MatrixNode* Matrix::available = nullptr;
int Matrix::matrixCount = 0;

istream& operator>>(istream& input, Matrix& m) {
    string line;
    int rows, cols, terms;
    if (!getline(input >> ws, line)) {
        return input;
    }
    istringstream dimensions(line);
    if (!(dimensions >> rows >> cols >> terms) || !(dimensions >> ws).eof() ||
        rows < 0 || cols < 0 || terms < 0 || terms > 1LL * rows * cols) {
        input.setstate(ios::failbit);
        return input;
    }
    Matrix temp(rows, cols);
    int lastRow = -1;
    int lastCol = -1;
    // 讀完指定筆數就停，下一個矩陣或選單可以接著讀。
    for (int i = 0; i < terms; i++) {
        if (!getline(input >> ws, line)) {
            return input;
        }
        istringstream record(line);
        int row, col, value;
        if (!(record >> row >> col >> value) || !(record >> ws).eof() ||
            row < 0 || row >= rows || col < 0 || col >= cols || value == 0 ||
            row < lastRow || (row == lastRow && col <= lastCol)) {
            input.setstate(ios::failbit);
            return input;
        }
        temp.Append(row, col, value);
        lastRow = row;
        lastCol = col;
    }
    m = temp;
    return input;
}

ostream& operator<<(ostream& output, const Matrix& m) {
    output << m.Rows() << ' ' << m.Cols() << ' ' << m.headnode->triple.value << '\n';
    for (int row = 0; row < m.Rows(); row++) {
        MatrixNode* p = m.headers[row]->right;
        while (p != m.headers[row]) {
            output << row << ' ' << p->triple.col << ' ' << p->triple.value << '\n';
            p = p->right;
        }
    }
    return output;
}

void PrintDense(ostream& output, const Matrix& m) {
    for (int row = 0; row < m.Rows(); row++) {
        MatrixNode* head = m.headers[row];
        MatrixNode* p = head->right;
        for (int col = 0; col < m.Cols(); col++) {
            if (col != 0) {
                output << ' ';
            }
            // 走到非零節點的位置才取值，其餘位置顯示 0。
            if (p != head && p->triple.col == col) {
                output << p->triple.value;
                p = p->right;
            } else {
                output << 0;
            }
        }
        output << '\n';
    }
}

int main() {
    Matrix a, b;
    cout << "Matrix A:\n";
    if (!(cin >> a)) {
        cerr << "Invalid matrix A\n";
        return 1;
    }
    cout << "Matrix B:\n";
    if (!(cin >> b)) {
        cerr << "Invalid matrix B\n";
        return 1;
    }

    while (true) {
        cout << "\n1. (A + B)\n"
             << "2. (A - B)\n"
             << "3. (A * B)\n"
             << "4. Transpose\n"
             << "5. Show A and B\n"
             << "0. Exit\n"
             << "Choose: ";
        string choice;
        if (!(cin >> choice) || choice == "0") {
            return 0;
        }
        cout << '\n';

        try {
            if (choice == "1") {
                PrintDense(cout, a + b);
            } else if (choice == "2") {
                PrintDense(cout, a - b);
            } else if (choice == "3") {
                PrintDense(cout, a * b);
            } else if (choice == "4") {
                cout << "Transpose A or B: ";
                string target;
                if (!(cin >> target)) {
                    return 0;
                }
                cout << '\n';
                if (target == "A" || target == "a") {
                    PrintDense(cout, a.Transpose());
                } else if (target == "B" || target == "b") {
                    PrintDense(cout, b.Transpose());
                } else {
                    cout << "Please enter A or B.\n";
                }
            } else if (choice == "5") {
                PrintDense(cout, a);
                cout << '\n';
                PrintDense(cout, b);
            } else {
                cout << "Invalid choice.\n";
            }
        } catch (const char* message) {
            cout << "Error: " << message << '\n';
        }
    }
}
```

## 效能分析

令 A 為 r×k，B 為 k×c，tA、tB、tC 為各矩陣的非零項數；h 為單一矩陣的 `max(列數,行數)`，hC 為結果的表頭數。

| 函式 | 時間複雜度 |
|---|---|
| 輸入 `>>` | O(h+t)，另加清除目標舊內容的時間 |
| 輸出 << | O(r+t) |
| 完整矩陣顯示 PrintDense() | O(r×c+r) |
| 複製建構子 | O(h+t) |
| 指派 `=` | O(h來源+t來源+h舊+t舊)；自我指派 O(1) |
| 解構子 | O(h+t)；最後一個矩陣另加 Available List 的釋放時間 O(P) |
| 加、減 | O(hC+r+tA+tB) |
| 乘 | 上界為 O(hC+r×c+c×tA+r×tB+tC) |
| 轉置 | O(h+t) |

每個矩陣需要 h+t+1 個節點，以及三個長度為 h 的指標陣列，空間為 O(h+t)。Available List 若保留 P 個節點，另外佔 O(P) 空間。

加減法的主要成本是合併兩條排序串列。乘法會嘗試 A 的列與 B 的行配對，再同步走訪兩邊的非零項；因此不只計算非零值相乘的次數。轉置直接沿行方向走訪，不需要重新排序。

### 與第 6 題表示法比較

第 6 題的簡化結構把全部非零項串成兩條全域環狀串列，分別依 row、col 排序，共用一個表頭，另外用一個節點存尺寸，需要 t+2 個節點。本程式使用各列、行的表頭，則需要 h+t+1 個節點。

簡化結構可省去 O(h) 個表頭，輸出、複製及回收只需走訪非零節點。本節結構另有表頭建立及回收的 O(h) 成本，但能利用表頭直接找到指定列或行。兩種結構的加減法皆可合併排序資料；乘法與轉置的時間則取決於是否另外保留列行起點及尾端指標。若簡化結構每次都從全域串列開頭搜尋，會增加走訪成本。

## 測試與驗證

在 PowerShell 編譯並執行：

~~~powershell
g++ -std=c++17 -Wall -Wextra -pedantic src/main.cpp -o matrix.exe
./matrix.exe
~~~

先輸入依課堂照片重組的 A，再輸入照片中的 B，最後輸入 5：

~~~text
3 3 3
0 1 3
1 1 3
2 1 4
3 3 3
0 0 1
1 1 4
1 2 3
5
~~~

畫面顯示：

~~~text
0 3 0
0 3 0
0 4 0

1 0 0
0 4 3
0 0 0
~~~

加、減、乘及 A、B 轉置均與手算結果一致，也測試了全零矩陣、拒絕零值三元組及選 0 離開。

## 申論及開發報告

列尾與行尾分開保存在 `rowLast`、`colLast`，每次加入節點都直接維持環狀連結。這會多用兩個指標陣列，但插入步驟較直接，每項仍只需要 O(1) 的接鏈時間。

指派採先清除、再建立及複製的方式，並檢查 `this != &a`。解構時每個資料節點只回收一次，最後再釋放 Available List，避免同一節點重複回收或留下未使用的節點。
