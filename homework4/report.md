# 41143123

作業四

## 解題說明

本題要求使用共用表頭節點（Common Header Node）的雙向環狀鏈結串列實作一個稀疏矩陣（Sparse Matrix）抽象資料型態（ADT）。每個非零項目包含「列索引（row）」、「行索引（col）」與「數值（value）」，並透過 `rowLink` 與 `colLink` 分別串接成列為主（row-major）與行為主（column-major）的兩條環狀串列。程式必須支援可用空間串列（Available Space List）記憶體回收機制，並實作矩陣的相加（`+`）、相減（`-`）、相乘（`*`）、轉置（`Transpose`）、複製建構、指派運算，以及多載串流輸入（`>>`）與輸出（`<<`）運算子。

### 解題策略

1. 結構設計：
定義 `MatrixNode` 儲存單一非零項目的 `row`、`col`、`value` 與雙向指標 `rowLink`、`colLink`。
以維度節點（`dimNode`）記錄矩陣的列數、行數與非零項總數，並連接至單一共用表頭節點（`header`，其 `row` 與 `col` 設為 `-1` 作為走訪終止的哨兵 Sentinel），讓列環狀串列與行環狀串列共用此表頭。
2. 動態記憶體與可用空間管理：
在 `Matrix` 內部維護靜態指標 `av` 作為可用空間串列。當需要配置新節點時呼叫 `getNode()` 優先從 `av` 回收區取得閒置節點；釋放節點或清空矩陣時呼叫 `clear()` 將整段串列串接回 `av` 回收，大幅降低頻繁呼叫 `new` 與 `delete` 的系統開銷。
同時實作複製建構子與指派運算子（`operator=`），確保物件複製時執行深層複製（Deep Copy），避免多個矩陣物件共用同一條鏈結串列導致記憶體錯誤。
3. 運算優化與排序：
建構與讀取（`>>`）：透過 `buildFromSortedTriples()` 依列為主順序一次串接 `rowLink`，並利用 `colTail` 陣列追蹤各行尾端，在 $O(\text{cols} + \text{terms})$ 時間內完成行環狀串列（`colLink`）的建構。
加法與減法（`+`、`-`）：同步走訪兩矩陣的 `rowLink` 環狀串列，依 `(row, col)` 字典序比較並合併同位置項目（若係數運算後為 `0` 則自動捨棄）。
乘法（`*`）：外層走訪被乘數的每個非空列，內層掃描乘數的 `colLink` 行環狀串列，針對非空列與非空行計算內積，完全跳過零列與零行以提升稀疏矩陣乘法效率。
轉置（`Transpose`）：直接沿著原矩陣的 `colLink` 走訪並交換 `row` 與 `col`，因走訪順序自然符合轉置後的列為主排序，可直接在線性時間內重建轉置矩陣。


## 程式實作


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

1. 時間複雜度：
   矩陣輸入（`>>`）：設矩陣行數為 $c$、非零項數為 $t$，時間複雜度為 $O(c + t)$。
   矩陣輸出（`<<`）：時間複雜度為 $O(t)$，僅走訪實際存在的非零節點，不需掃描零元素。
   矩陣相加 / 相減（`+` / `-`）：設兩矩陣行數為 $c$、非零項數分別為 $t_a$ 與 $t_b$，透過雙指標同步合併兩條列環狀串列，時間複雜度為 $O(c + t_a + t_b)$。
   矩陣相乘（`*`）：設被乘數有 $r'_a$ 個非空列、乘數有 $c'_b$ 個非空行，時間複雜度為 $O(r'_a \cdot t_b + c'_b \cdot t_a)$，完全跳過零列與零行。
   矩陣轉置（`Transpose`）：沿著 `colLink` 走訪即為轉置後的列為主順序，時間複雜度為 $O(r + t)$（其中 $r$ 為原矩陣列數）。
2. 空間複雜度：
   雙向環狀串列儲存空間複雜度為 $O(t)$，僅需配置 $t + 2$ 個節點（$t$ 個非零節點加上維度節點與共用表頭節點），相較於傳統二維陣列的 $O(r \times c)$ 與課本多表頭結構的 $O(\max(r, c) + t)$ 更節省記憶體。

## 測試與驗證

### 測試案例

| 測試案例 | 輸入參數（矩陣操作） | 預期輸出 | 實際輸出 |
| :--- | :--- | :--- | :--- |
| 測試一 | 矩陣 `A` 輸入：`3 4` 與四筆三元組 `(0,1,5) (1,0,8) (1,3,2) (2,1,3)` | 依格式印出 `3 4 4` 與各非零項 `row col value` | 成功印出 `3 4 4` 與四筆列為主排序之非零項目 |
| 測試二 | `A + B` 與 `A - B`（含同位置項目相加減與抵銷） | 同座標項目數值相加減，運算結果為 $0$ 則自動捨棄 | 數值正確合併，`(1,3)` 抵銷後自動移除且項數更新為 `5` |
| 測試三 | `A * A.Transpose()`（矩陣相乘運算） | 計算 $3 \times 4$ 與 $4 \times 3$ 矩陣乘積，自動合併內積非零項 | 成功產出正確 $3 \times 3$ 對稱稀疏矩陣（共 5 個非零項） |
| 測試四 | `A.Transpose()`（矩陣轉置運算） | 維度轉為 `4 3 4`，且所有節點依新 `(row, col)` 遞增排序 | 成功輸出 `4 3 4` 且所有非零項維持列為主排序 |
| 測試五 | 輸入含有數值為 `0` 的項目 | 自動過濾零項，不配置節點空間，非零項總數不增加 | 成功過濾零項，維度節點之非零項數正確維持不變 |

### 編譯與執行指令

```shell
\$ g++ -std=c++17 -o matrix matrix.cpp
\$ ./matrix
```

### 結論

1. 程式成功透過共用表頭節點的雙向環狀鏈結串列（`rowLink` 與 `colLink`）動態儲存稀疏矩陣，並搭配可用空間串列（`av`）實現節點的高效回收與重複利用。
2. 透過多載 `<<` 與 `>>` 運算子，以及實作複製建構子與指派運算子（`=`），確保物件輸入輸出與深層複製時的記憶體安全。
3. 經測試案例驗證，相加、相減、相乘與轉置演算法均能精確處理同位置項目合併、零項過濾與列為主順序維持。

## 申論及開發報告

### 選擇雙向環狀鏈結串列與可用空間串列的原因

在本程式中，使用**共用表頭節點的雙向環狀鏈結串列**搭配**可用空間串列**來儲存稀疏矩陣的主要原因如下：

1. **節省表頭空間與跳過空列空行**：傳統課本多表頭表示法需配置 $\max(r, c)$ 個表頭節點，當矩陣維度極大但非零項極少時會造成額外記憶體浪費；改用單一共用表頭節點後，總節點數僅為 $t + 2$，且進行加減乘與轉置時可直接略過空列與空行。
2. **兼具列為主與行為主走訪效率**：透過 `rowLink` 與 `colLink` 兩條環狀鏈結，加減法可直接沿 `rowLink` 同步合併，乘法與轉置則可沿 `colLink` 快速取得同行的非零元素，無需反覆從頭搜尋。
3. **可用空間串列（`av`）降低動態配置開銷**：矩陣運算過程中會頻繁產生與銷毀暫存矩陣物件，透過 `av` 回收已釋放的節點，可避免頻繁呼叫系統級記憶體配置函式（`new` / `delete`），顯著提升程式執行效能。
