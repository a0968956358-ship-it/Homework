#include <iostream>
#include <vector>
#include <stdexcept>

using namespace std;

class Matrix;

class MatrixNode {
    friend class Matrix;
    friend istream& operator>>(istream& is, Matrix& m);
    friend ostream& operator<<(ostream& os, const Matrix& m);

private:
    int row, col;
    double value;
    MatrixNode *rowLink, *colLink;

public:
    MatrixNode(int r = 0, int c = 0, double v = 0.0)
        : row(r), col(c), value(v), rowLink(nullptr), colLink(nullptr) {}
};

class Matrix {
private:
    MatrixNode* dimNode;
    static MatrixNode* av;

    static MatrixNode* getNode(int r = 0, int c = 0, double v = 0.0) {
        if (av) {
            MatrixNode* node = av;
            av = av->rowLink;
            node->row = r;
            node->col = c;
            node->value = v;
            node->rowLink = node->colLink = nullptr;
            return node;
        }
        return new MatrixNode(r, c, v);
    }

    void initEmpty(int r, int c) {
        dimNode = getNode(r, c, 0);
        MatrixNode* header = getNode(-1, -1, 0);
        header->rowLink = header;
        header->colLink = header;
        dimNode->rowLink = header;
    }

    void clear() {
        if (!dimNode) return;
        MatrixNode* header = dimNode->rowLink;
        MatrixNode* curr = header;
        while (curr->rowLink != header) {
            curr = curr->rowLink;
        }
        curr->rowLink = av;
        av = dimNode;
        dimNode = nullptr;
    }

    void buildFromSortedTriples(int r, int c, const vector<MatrixNode>& items) {
        initEmpty(r, c);
        MatrixNode* header = dimNode->rowLink;
        MatrixNode* rowTail = header;
        vector<MatrixNode*> colTail(c, nullptr);

        for (const auto& item : items) {
            if (item.value == 0.0) continue;
            MatrixNode* node = getNode(item.row, item.col, item.value);
            dimNode->value += 1;

            rowTail->rowLink = node;
            rowTail = node;

            if (!colTail[item.col]) {
                node->colLink = node;
            } else {
                node->colLink = colTail[item.col]->colLink;
                colTail[item.col]->colLink = node;
            }
            colTail[item.col] = node;
        }
        rowTail->rowLink = header;

        MatrixNode* prevColTail = header;
        for (int j = 0; j < c; ++j) {
            if (colTail[j]) {
                MatrixNode* colHead = colTail[j]->colLink;
                prevColTail->colLink = colHead;
                prevColTail = colTail[j];
            }
        }
        prevColTail->colLink = header;
    }

public:
    Matrix(int r = 0, int c = 0) {
        initEmpty(r, c);
    }

    Matrix(const Matrix& a) {
        dimNode = nullptr;
        *this = a;
    }

    const Matrix& operator=(const Matrix& a) {
        if (this == &a) return *this;
        clear();

        int r = a.dimNode->row;
        int c = a.dimNode->col;
        vector<MatrixNode> items;
        items.reserve(static_cast<size_t>(a.dimNode->value));

        MatrixNode* aHeader = a.dimNode->rowLink;
        for (MatrixNode* curr = aHeader->rowLink; curr != aHeader; curr = curr->rowLink) {
            items.emplace_back(curr->row, curr->col, curr->value);
        }
        buildFromSortedTriples(r, c, items);
        return *this;
    }

    ~Matrix() {
        clear();
    }

    friend istream& operator>>(istream& is, Matrix& m) {
        int r, c;
        if (!(is >> r >> c)) return is;

        m.clear();
        vector<MatrixNode> items;
        int row, col;
        double val;
        while (is >> row >> col >> val) {
            items.emplace_back(row, col, val);
        }
        m.buildFromSortedTriples(r, c, items);
        return is;
    }

    friend ostream& operator<<(ostream& os, const Matrix& m) {
        os << m.dimNode->row << " " << m.dimNode->col << " "
           << static_cast<int>(m.dimNode->value) << "\n";
        MatrixNode* header = m.dimNode->rowLink;
        for (MatrixNode* curr = header->rowLink; curr != header; curr = curr->rowLink) {
            os << curr->row << " " << curr->col << " " << curr->value << "\n";
        }
        return os;
    }

    Matrix operator+(const Matrix& b) const {
        if (dimNode->row != b.dimNode->row || dimNode->col != b.dimNode->col) {
            throw invalid_argument("Incompatible dimensions");
        }
        int r = dimNode->row, c = dimNode->col;
        vector<MatrixNode> items;

        MatrixNode* aHead = dimNode->rowLink;
        MatrixNode* bHead = b.dimNode->rowLink;
        MatrixNode* pa = aHead->rowLink;
        MatrixNode* pb = bHead->rowLink;

        while (pa != aHead && pb != bHead) {
            if (pa->row < pb->row || (pa->row == pb->row && pa->col < pb->col)) {
                items.emplace_back(pa->row, pa->col, pa->value);
                pa = pa->rowLink;
            } else if (pb->row < pa->row || (pb->row == pa->row && pb->col < pa->col)) {
                items.emplace_back(pb->row, pb->col, pb->value);
                pb = pb->rowLink;
            } else {
                double sum = pa->value + pb->value;
                if (sum != 0.0) items.emplace_back(pa->row, pa->col, sum);
                pa = pa->rowLink;
                pb = pb->rowLink;
            }
        }
        while (pa != aHead) {
            items.emplace_back(pa->row, pa->col, pa->value);
            pa = pa->rowLink;
        }
        while (pb != bHead) {
            items.emplace_back(pb->row, pb->col, pb->value);
            pb = pb->rowLink;
        }

        Matrix result;
        result.clear();
        result.buildFromSortedTriples(r, c, items);
        return result;
    }

    Matrix operator-(const Matrix& b) const {
        if (dimNode->row != b.dimNode->row || dimNode->col != b.dimNode->col) {
            throw invalid_argument("Incompatible dimensions");
        }
        int r = dimNode->row, c = dimNode->col;
        vector<MatrixNode> items;

        MatrixNode* aHead = dimNode->rowLink;
        MatrixNode* bHead = b.dimNode->rowLink;
        MatrixNode* pa = aHead->rowLink;
        MatrixNode* pb = bHead->rowLink;

        while (pa != aHead && pb != bHead) {
            if (pa->row < pb->row || (pa->row == pb->row && pa->col < pb->col)) {
                items.emplace_back(pa->row, pa->col, pa->value);
                pa = pa->rowLink;
            } else if (pb->row < pa->row || (pb->row == pa->row && pb->col < pa->col)) {
                items.emplace_back(pb->row, pb->col, -pb->value);
                pb = pb->rowLink;
            } else {
                double diff = pa->value - pb->value;
                if (diff != 0.0) items.emplace_back(pa->row, pa->col, diff);
                pa = pa->rowLink;
                pb = pb->rowLink;
            }
        }
        while (pa != aHead) {
            items.emplace_back(pa->row, pa->col, pa->value);
            pa = pa->rowLink;
        }
        while (pb != bHead) {
            items.emplace_back(pb->row, pb->col, -pb->value);
            pb = pb->rowLink;
        }

        Matrix result;
        result.clear();
        result.buildFromSortedTriples(r, c, items);
        return result;
    }

    Matrix operator*(const Matrix& b) const {
        if (dimNode->col != b.dimNode->row) {
            throw invalid_argument("Incompatible dimensions");
        }
        int r = dimNode->row;
        int c = b.dimNode->col;
        vector<MatrixNode> items;

        MatrixNode* aHead = dimNode->rowLink;
        MatrixNode* bHead = b.dimNode->rowLink;
        MatrixNode* pa = aHead->rowLink;

        while (pa != aHead) {
            int currRow = pa->row;
            MatrixNode* rowStart = pa;

            MatrixNode* pb = bHead->colLink;
            while (pb != bHead) {
                int currCol = pb->col;
                double sum = 0.0;
                MatrixNode* aPtr = rowStart;

                while (aPtr != aHead && aPtr->row == currRow && pb != bHead && pb->col == currCol) {
                    if (aPtr->col < pb->row) {
                        aPtr = aPtr->rowLink;
                    } else if (pb->row < aPtr->col) {
                        pb = pb->colLink;
                    } else {
                        sum += aPtr->value * pb->value;
                        aPtr = aPtr->rowLink;
                        pb = pb->colLink;
                    }
                }
                if (sum != 0.0) {
                    items.emplace_back(currRow, currCol, sum);
                }
                while (pb != bHead && pb->col == currCol) {
                    pb = pb->colLink;
                }
            }
            while (pa != aHead && pa->row == currRow) {
                pa = pa->rowLink;
            }
        }

        Matrix result;
        result.clear();
        result.buildFromSortedTriples(r, c, items);
        return result;
    }

    Matrix Transpose() const {
        int r = dimNode->col;
        int c = dimNode->row;
        vector<MatrixNode> items;
        items.reserve(static_cast<size_t>(dimNode->value));

        MatrixNode* header = dimNode->rowLink;
        for (MatrixNode* curr = header->colLink; curr != header; curr = curr->colLink) {
            items.emplace_back(curr->col, curr->row, curr->value);
        }

        Matrix result;
        result.clear();
        result.buildFromSortedTriples(r, c, items);
        return result;
    }
};

MatrixNode* Matrix::av = nullptr;

