#include <cmath>
#include <iostream>
using namespace std;

struct Term {
    int coef;
    int exp;

    Term(int c = 0, int e = 0) : coef(c), exp(e) {}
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

    bool operator!=(const ChainIterator& other) const {
        return current != other.current;
    }
};

template <class T>
class Chain {
private:
    ChainNode<T>* header;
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
        length = 0;
    }

    Chain(const Chain& other) : Chain() {
        ChainNode<T>* last = header;
        for (iterator it = other.Begin(); it != other.End(); ++it) {
            InsertAfter(last, *it);
            last = last->link;
        }
    }

    Chain& operator=(const Chain& other) {
        if (this != &other) {
            Clear();
            ChainNode<T>* last = header;
            for (iterator it = other.Begin(); it != other.End(); ++it) {
                InsertAfter(last, *it);
                last = last->link;
            }
        }
        return *this;
    }

    ~Chain() {
        Clear();
        ReturnNode(header);
    }

    void Clear() {
        while (header->link != header)
            EraseAfter(header);
    }

    void InsertAfter(ChainNode<T>* previous, const T& value) {
        previous->link = GetNode(value, previous->link);
        length++;
    }

    void EraseAfter(ChainNode<T>* previous) {
        ChainNode<T>* removed = previous->link;
        if (removed == header)
            return;
        previous->link = removed->link;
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

    void AddTerm(int coef, int exp) {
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

    float Evaluate(float x) const {
        float value = 0;
        for (typename Chain<T>::iterator it = terms.Begin();
             it != terms.End(); ++it)
            value += it->coef * pow(x, it->exp);
        return value;
    }

    friend istream& operator>>(istream& in, Polynomial& p) {
        int count;
        if (!(in >> count))
            return in;

        p.terms.Clear();
        for (int i = 0; i < count; i++) {
            int coef, exp;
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

    float x;
    cout << "Enter x: ";
    if (!(cin >> x))
        return 1;

    cout << "A(" << x << ") = " << a.Evaluate(x) << '\n';
    cout << "B(" << x << ") = " << b.Evaluate(x) << '\n';
    return 0;
}

int main() {
    int result = Run();
    Chain<Term>::FreeAvailable();
    return result;
}
