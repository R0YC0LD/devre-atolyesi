#pragma once
#include <QVector>

class DisjointSet {
public:
    explicit DisjointSet(int count = 0)
    {
        for (int i = 0; i < count; ++i) add();
    }
    int add()
    {
        parent_ << int(parent_.size());
        return int(parent_.size()) - 1;
    }
    int root(int i)
    {
        while (parent_[i] != i) i = parent_[i] = parent_[parent_[i]];
        return i;
    }
    // İki öğe zaten aynı kümedeyse false döner.
    bool join(int a, int b)
    {
        a = root(a);
        b = root(b);
        parent_[a] = b;
        return a != b;
    }

private:
    QVector<int> parent_;
};
