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
