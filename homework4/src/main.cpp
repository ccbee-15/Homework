#include <iostream>
#include <fstream>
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
    int rows, cols;
    if (!getline(input, line)) {
        return input;
    }
    istringstream dimensions(line);
    if (!(dimensions >> rows >> cols) || !(dimensions >> ws).eof() || rows < 0 || cols < 0) {
        input.setstate(ios::failbit);
        return input;
    }
    Matrix temp(rows, cols);
    int lastRow = -1;
    int lastCol = -1;
    while (getline(input, line)) {
        if (line.find_first_not_of(" \t\r") == string::npos) {
            continue;
        }
        istringstream record(line);
        int row, col, value;
        if (!(record >> row >> col >> value) || !(record >> ws).eof() ||
            row < 0 || row >= rows || col < 0 || col >= cols ||
            row < lastRow || (row == lastRow && col <= lastCol)) {
            input.setstate(ios::failbit);
            return input;
        }
        temp.Append(row, col, value);
        lastRow = row;
        lastCol = col;
    }
    if (input.bad()) {
        return input;
    }
    input.clear(input.rdstate() & ~ios::failbit);
    m = temp;
    return input;
}

ostream& operator<<(ostream& output, const Matrix& m) {
    output << m.Rows() << ' ' << m.Cols() << '\n';
    for (int row = 0; row < m.Rows(); row++) {
        MatrixNode* p = m.headers[row]->right;
        while (p != m.headers[row]) {
            output << row << ' ' << p->triple.col << ' ' << p->triple.value << '\n';
            p = p->right;
        }
    }
    return output;
}

int main(int argc, char* argv[]) {
    if (argc != 3 && argc != 4) {
        cerr << "Usage: matrix transpose A.txt\n";
        cerr << "       matrix add|sub|mul A.txt B.txt\n";
        return 1;
    }
    try {
        string operation = argv[1];
        if ((operation == "transpose" && argc != 3) ||
            (operation != "transpose" &&
             (argc != 4 || (operation != "add" && operation != "sub" && operation != "mul")))) {
            throw "Invalid operation or argument count";
        }
        Matrix a;
        ifstream first(argv[2]);
        if (!first || !(first >> a)) {
            throw "Invalid matrix file A";
        }
        if (operation == "transpose") {
            cout << a.Transpose();
        } else {
            Matrix b;
            ifstream second(argv[3]);
            if (!second || !(second >> b)) {
                throw "Invalid matrix file B";
            }
            if (operation == "add") {
                cout << a + b;
            } else if (operation == "sub") {
                cout << a - b;
            } else {
                cout << a * b;
            }
        }
    } catch (const char* message) {
        cerr << "Error: " << message << '\n';
        return 1;
    }
    return 0;
}
