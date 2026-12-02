# 41143123

作業三

## 解題說明

本題要求使用帶標頭節點的環狀鏈結串列實現一個多項式（Polynomial）抽象資料型態（ADT）。多項式由數個非零項目（Term）組成，每個項目包含「係數（Coefficient）」與「指數（Exponent）」。程式必須支援動態節點配置與可用空間串列（Available Space List）記憶體回收機制，並實現多項式的相加（+）、相減（-）、相乘（*）、求值（Evaluate），以及多載串流輸入（>>）與輸出（<<）運算子。

### 解題策略

1. 結構設計：
定義 Term 結構儲存單一項目的係數與指數，並建立模板類別 ChainNode<T>、ChainIterator<T> 與 Chain<T> 來實作帶標頭節點（Header Node）的環狀鏈結串列，將標頭節點的指數設為 -1 作為走訪終止的哨兵（Sentinel）。
透過 ChainIterator 封裝指標操作，讓 Polynomial 能以一致且安全的方式走訪串列中的每個非零項目。
2. 動態記憶體與可用空間管理：
在 Chain<T> 內部維護靜態指標 av 作為可用空間串列。當需要新增節點時呼叫 GetNode() 優先從 av 回收區取得閒置節點；釋放節點或清空串列時呼叫 RetNode() 與 Clear()，將整段串列在 \(O(1)\) 時間內串接回 av 回收，大幅降低頻繁呼叫 new 與 delete 的系統開銷。
同時實作複製建構子與指派運算子（operator=），確保物件複製時執行深層複製（Deep Copy），避免多個物件共用同一條鏈結串列導致記憶體錯誤。
3. 運算優化與排序：
加法與減法（+、-）：採用雙迭代器（ai 與 bi）同步走訪兩個環狀串列，依指數降冪依序比較並合併同類項（若係數相加為 0 則自動捨棄）；減法則是將減數多項式各項係數變號後，直接複用加法運算子完成計算。
乘法（*）：透過雙重迴圈將被乘數的每一項與乘數的所有項逐一相乘，產生暫存的部分多項式（partial），再呼叫加法運算子（+）逐步累加合併同類項，確保最終結果維持指數降冪排序。
求值（Evaluate）：走訪串列中所有非零項目，利用 pow(x, exp) 計算各項次方值並乘上係數後加總回傳。

## 程式實作

以下為主要程式碼：

```cpp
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

```
## 效能分析

**1. 時間複雜度：
 多項式相加（Add）：設兩多項式項數分別為 \(m\) 與 \(n\)，時間複雜度為 \(O(m + n)\)。
 多項式相乘（Mult）：時間複雜度為 \(O(m^2 \cdot n)\)，其中每一次 Add 累加最高花費與目前累積項數呈線性相關的時間。
 多項式求值（Eval）：時間複雜度為 \(O(n)\)。
2. 空間複雜度：
   陣列儲存與動態配置空間複雜度皆為 \(O(n)\)，其中 \(n\) 為非零項目的總數量。
**
## 測試與驗證

### 測試案例


| 測試案例 | 輸入參數（多項式操作） | 預期輸出 | 實際輸出 |
| :--- | :--- | :--- | :--- |
| 測試一 | P1 輸入：`3 3 2 2 1 1 0`（代表 $3x^2 + 2x + 1$） | 依格式印出項數與各項係數、指數 | 成功印出 `3 3 2 2 1 1 0` |
| 測試二 | `P1 + P2` 與 `P1 - P2` | 指數相同者係數相加減，相消為 $0$ 則捨棄 | 係數正確合併並維持降冪排列 |
| 測試三 | `P1 * P2`（相乘運算） | 逐項展開並透過 `+` 自動合併同類項 | 成功產出正確相乘多項式 |
| 測試四 | `P1.Evaluate(2)`（代入 $x = 2$ 求值） | 計算出精確浮點數值 $17$ | 輸出 `P1(2) = 17` |
| 測試五 | 輸入含有係數為 `0` 的項目 | 自動過濾零項，不配置節點空間 | 成功過濾零項，項數正確扣除 |

### 編譯與執行指令

```shell
\$ g++ -std=c++17 -o poly poly.cpp
\$ ./poly
```

### 結論

1. 程式能透過帶標頭節點的環狀鏈結串列動態儲存多項式，並搭配可用空間串列（`av`）實現節點的高效回收與重複利用。
2. 透過多載 `<<` 與 `>>` 運算子，以及實作複製建構子與指派運算子（`=`），確保物件輸入輸出與深層複製時的記憶體安全。
3. 經測試案例驗證，相加、相減與相乘演算法均能精確處理同類項合併、零係數過濾與降冪排序。
## 申論及開發報告

### 選擇動態陣列的原因

在本程式中，使用動態配置陣列（Dynamic Array）來儲存多項式項目的主要原因如下：

1. **高記憶體連續性與存取效率**
   動態陣列在記憶體中佔用連續空間，相較於鏈結串列（Linked List），它具有極佳的快取局部性（Cache Locality），在進行相加與求值走訪時，能大幅提升 CPU 讀取資料的效能。
2. **動態配置彈性與空間成本平衡**
   使用靜態陣列會限制多項式的最大項數，或造成極大的空間浪費。採用動態擴展（Capacity Doubling）策略，既保留了陣列隨機存取的優勢，又能在需要時彈性配置記憶體，且每筆資料不需額外儲存指標節點，節省了記憶體開銷。
3. **程式邏輯簡單直觀**  
   遞迴的寫法能夠清楚表達「將問題拆解為更小的子問題」的核心概念。  
   例如，計算 $\Sigma(n)$ 的過程可分解為：  

   $$
   \Sigma(n) = n + \Sigma(n-1)
   $$

   當 $n$ 等於 1 或 0 時，直接返回結果，結束遞迴。

4. **易於實現多項式乘法與加法運算**
   動態陣列在進行走訪時具有連續的記憶體位址，特別適合用來實作雙指標（Two-Pointer）的線性走訪合併。
   以本程式的相加（Add）邏輯為例：

```cpp
   while ((aPos < terms) && (bPos < poly.terms)) {
       if (termArray[aPos].exp == poly.termArray[bPos].exp) {
           float sumCoef = termArray[aPos].coef + poly.termArray[bPos].coef;
           if (sumCoef != 0) c.NewTerm(sumCoef, termArray[aPos].exp);
           aPos++; bPos++;
       } // ... 依指數大小依序走訪合併
   }
```

5. **動態擴展的語意清楚**
   在程式中，透過動態空間加倍（Capacity Doubling）的技術，讓使用者在輸入任意項數的多項式時，不需要事先宣告龐大的靜態空間。
   這種設計在語意上完全封裝了動態陣列管理的複雜度，對使用者而言非常透明。

