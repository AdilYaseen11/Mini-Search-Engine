// MaxHeap.h
// PRIORITY QUEUE built as an array based MAX HEAP, for Top-K results.
// The result with the highest score is always at index 0 (the root).
//
// For the item at index i:
//   parent = (i - 1) / 2     left child = 2*i + 1     right child = 2*i + 2

#ifndef MAXHEAP_H
#define MAXHEAP_H

#include <vector>
#include "SearchResult.h"
using namespace std;

class MaxHeap
{
private:
    vector<SearchResult> heap;   // used like an array that can grow

    int parent(int i)
    {
        return (i - 1) / 2;
    }

    int leftChild(int i)
    {
        return 2 * i + 1;
    }

    int rightChild(int i)
    {
        return 2 * i + 2;
    }

    // "a" should be above "b" if it has a higher score.
    // Equal score: the smaller document ID goes first.
    bool isHigher(SearchResult a, SearchResult b)
    {
        if (a.score != b.score)
            return a.score > b.score;
        return a.docId < b.docId;
    }

    void swapItems(int a, int b)
    {
        SearchResult temp = heap[a];
        heap[a] = heap[b];
        heap[b] = temp;
    }

public:
    bool isEmpty()
    {
        return heap.size() == 0;
    }

    int size()
    {
        return (int)heap.size();
    }

    // INSERT: put the item at the end, then move it UP
    // while it is higher than its parent.  O(log n)
    void insert(SearchResult item)
    {
        heap.push_back(item);
        int i = (int)heap.size() - 1;

        while (i > 0 && isHigher(heap[i], heap[parent(i)]))
        {
            swapItems(i, parent(i));
            i = parent(i);
        }
    }

    // DELETE MAX: take the root, move the last item to the root,
    // then move it DOWN while a child is higher.  O(log n)
    SearchResult deleteMax()
    {
        SearchResult best = heap[0];
        heap[0] = heap[heap.size() - 1];
        heap.pop_back();

        int i = 0;
        int n = (int)heap.size();
        while (true)
        {
            int largest = i;
            int left = leftChild(i);
            int right = rightChild(i);

            if (left < n && isHigher(heap[left], heap[largest]))
                largest = left;
            if (right < n && isHigher(heap[right], heap[largest]))
                largest = right;

            if (largest == i)
                break;              // heap is correct again

            swapItems(i, largest);
            i = largest;
        }
        return best;
    }
};

#endif
