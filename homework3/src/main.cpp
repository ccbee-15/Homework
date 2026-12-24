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
