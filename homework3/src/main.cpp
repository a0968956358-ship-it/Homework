#include <iostream>
#include <cmath>
using namespace std;

struct Term {
    int coef;
    int exp;
    Term Set(int c, int e) { coef = c; exp = e; return *this; }
};

template <class T> class Chain;
template <class T> class ChainIterator;
class Polynomial;

template <class T>
class ChainNode {
    friend class Chain<T>;
    friend class ChainIterator<T>;
    friend class Polynomial;
private:
    T data;
    ChainNode<T>* link;
public:
    ChainNode(T element = T(), ChainNode<T>* next = nullptr) {
        data = element;
        link = next;
    }
};

template <class T>
class ChainIterator {
private:
    ChainNode<T>* current;
public:
    ChainIterator(ChainNode<T>* startNode = nullptr) { current = startNode; }
    T& operator*() const { return current->data; }
    T* operator->() const { return &current->data; }
    
    ChainIterator& operator++() {
        current = current->link;
        return *this;
    }
    ChainIterator operator++(int) {
        ChainIterator old = *this;
        current = current->link;
        return old;
    }
    bool operator!=(const ChainIterator right) const { return current != right.current; }
    bool operator==(const ChainIterator right) const { return current == right.current; }
};

template <class T>
class Chain {
    friend class Polynomial;
private:
    ChainNode<T>* header;
    static ChainNode<T>* av;

public:
    typedef ChainIterator<T> iterator;

    static ChainNode<T>* GetNode(const T& element = T(), ChainNode<T>* next = nullptr) {
        ChainNode<T>* x;
        if (av) {
            x = av;
            av = av->link;
            x->data = element;
            x->link = next;
        } else {
            x = new ChainNode<T>(element, next);
        }
        return x;
    }

    static void RetNode(ChainNode<T>*& x) {
        x->link = av;
        av = x;
        x = nullptr;
    }

    Chain() {
        header = GetNode();
        header->link = header;
    }

    ~Chain() {
        Clear();
        RetNode(header);
    }

    void Clear() {
        if (header->link != header) {
            ChainNode<T>* first = header->link;
            ChainNode<T>* last = header;
            while (last->link != header) {
                last = last->link;
            }
            last->link = av;
            av = first;
            header->link = header;
        }
    }

    void InsertBack(const T& e) {
        ChainNode<T>* newNode = GetNode(e, header);
        ChainNode<T>* last = header;
        while (last->link != header) {
            last = last->link;
        }
        last->link = newNode;
    }

    iterator Begin() const { return iterator(header->link); }
    iterator End() const { return iterator(header); }
};

template <class T>
ChainNode<T>* Chain<T>::av = nullptr;

class Polynomial {
private:
    Chain<Term> poly;

public:
    Polynomial() {
        poly.header->data.Set(0, -1);
    }

    Polynomial(const Polynomial& a) {
        poly.header->data.Set(0, -1);
        for (Chain<Term>::iterator it = a.poly.Begin(); it != a.poly.End(); ++it) {
            poly.InsertBack(*it);
        }
    }

    ~Polynomial() {}

    const Polynomial& operator=(const Polynomial& a) {
        if (this != &a) {
            poly.Clear();
            for (Chain<Term>::iterator it = a.poly.Begin(); it != a.poly.End(); ++it) {
                poly.InsertBack(*it);
            }
        }
        return *this;
    }

    friend istream& operator>>(istream& is, Polynomial& x) {
        x.poly.Clear();
        int n;
        if (!(is >> n)) return is;
        for (int i = 0; i < n; i++) {
            int c, e;
            is >> c >> e;
            if (c != 0) {
                Term temp;
                x.poly.InsertBack(temp.Set(c, e));
            }
        }
        return is;
    }

    friend ostream& operator<<(ostream& os, const Polynomial& x) {
        int count = 0;
        for (Chain<Term>::iterator it = x.poly.Begin(); it != x.poly.End(); ++it) {
            count++;
        }
        os << count;
        for (Chain<Term>::iterator it = x.poly.Begin(); it != x.poly.End(); ++it) {
            os << " " << it->coef << " " << it->exp;
        }
        return os;
    }

    Polynomial operator+(const Polynomial& b) const {
        Polynomial c;
        Chain<Term>::iterator ai = poly.Begin();
        Chain<Term>::iterator bi = b.poly.Begin();
        Term temp;

        while (ai != poly.End() && bi != b.poly.End()) {
            if (ai->exp == bi->exp) {
                int sum = ai->coef + bi->coef;
                if (sum != 0) c.poly.InsertBack(temp.Set(sum, ai->exp));
                ++ai; ++bi;
            } else if (ai->exp > bi->exp) {
                c.poly.InsertBack(temp.Set(ai->coef, ai->exp));
                ++ai;
            } else {
                c.poly.InsertBack(temp.Set(bi->coef, bi->exp));
                ++bi;
            }
        }
        while (ai != poly.End()) {
            c.poly.InsertBack(temp.Set(ai->coef, ai->exp));
            ++ai;
        }
        while (bi != b.poly.End()) {
            c.poly.InsertBack(temp.Set(bi->coef, bi->exp));
            ++bi;
        }
        return c;
    }

    Polynomial operator-(const Polynomial& b) const {
        Polynomial negB;
        Term temp;
        for (Chain<Term>::iterator bi = b.poly.Begin(); bi != b.poly.End(); ++bi) {
            negB.poly.InsertBack(temp.Set(-bi->coef, bi->exp));
        }
        return (*this) + negB;
    }

    Polynomial operator*(const Polynomial& b) const {
        Polynomial c;
        Term temp;
        for (Chain<Term>::iterator ai = poly.Begin(); ai != poly.End(); ++ai) {
            Polynomial partial;
            for (Chain<Term>::iterator bi = b.poly.Begin(); bi != b.poly.End(); ++bi) {
                int newCoef = ai->coef * bi->coef;
                int newExp = ai->exp + bi->exp;
                if (newCoef != 0) {
                    partial.poly.InsertBack(temp.Set(newCoef, newExp));
                }
            }
            c = c + partial;
        }
        return c;
    }

    float Evaluate(float x) const {
        float result = 0.0f;
        for (Chain<Term>::iterator it = poly.Begin(); it != poly.End(); ++it) {
            result += it->coef * pow(x, it->exp);
        }
        return result;
    }
};

int main() {
    Polynomial p1, p2;
    cout << "請輸入多項式 P1 (格式: 項數 係數1 指數1 ...): ";
    cin >> p1;
    cout << "請輸入多項式 P2 (格式: 項數 係數1 指數1 ...): ";
    cin >> p2;

    cout << "\nP1 = " << p1 << endl;
    cout << "P2 = " << p2 << endl;
    cout << "P1 + P2 = " << (p1 + p2) << endl;
    cout << "P1 - P2 = " << (p1 - p2) << endl;
    cout << "P1 * P2 = " << (p1 * p2) << endl;

    float x;
    cout << "\n請輸入 x 值以計算 P1(x): ";
    cin >> x;
    cout << "P1(" << x << ") = " << p1.Evaluate(x) << endl;

    return 0;
}

