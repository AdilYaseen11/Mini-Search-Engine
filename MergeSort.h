// MergeSort.h
// Module 10.6: Ranking and Sorting
// MERGE SORT puts the results in order of score, highest first.
//   1. Divide the list into two halves
//   2. Sort each half (recursion)
//   3. Merge the two sorted halves
// Time: O(n log n). It is stable: equal scores keep their order (by ID).

#ifndef MERGESORT_H
#define MERGESORT_H

#include <vector>
#include "SearchResult.h"
using namespace std;

void merge(vector<SearchResult>& list, int left, int mid, int right)
{
    // copy the two halves into temporary vectors
    vector<SearchResult> leftPart;
    vector<SearchResult> rightPart;
    for (int i = left; i <= mid; i++)
        leftPart.push_back(list[i]);
    for (int i = mid + 1; i <= right; i++)
        rightPart.push_back(list[i]);

    int i = 0;          // position in leftPart
    int j = 0;          // position in rightPart
    int k = left;       // position in list

    // take the bigger score each time
    while (i < (int)leftPart.size() && j < (int)rightPart.size())
    {
        if (leftPart[i].score >= rightPart[j].score)
        {
            list[k] = leftPart[i];
            i++;
        }
        else
        {
            list[k] = rightPart[j];
            j++;
        }
        k++;
    }

    // copy whatever is left
    while (i < (int)leftPart.size())
    {
        list[k] = leftPart[i];
        i++;
        k++;
    }
    while (j < (int)rightPart.size())
    {
        list[k] = rightPart[j];
        j++;
        k++;
    }
}

void mergeSort(vector<SearchResult>& list, int left, int right)
{
    if (left < right)
    {
        int mid = (left + right) / 2;
        mergeSort(list, left, mid);
        mergeSort(list, mid + 1, right);
        merge(list, left, mid, right);
    }
}

#endif
