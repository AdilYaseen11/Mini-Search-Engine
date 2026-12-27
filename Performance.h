// Performance.h
// Performance comparison: INDEXED search (hash table) vs LINEAR search.
// Each search is repeated many times because one search is too fast to measure.
// Then the same test is done on bigger collections (documents copied 10x and 100x).

#ifndef PERFORMANCE_H
#define PERFORMANCE_H

#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <ctime>
#include "SearchEngine.h"
using namespace std;

// Average time of one search in milliseconds
double timeSearch(SearchEngine& engine, string query, bool useIndex, int repeats, int& resultCount)
{
    clock_t start = clock();
    for (int i = 0; i < repeats; i++)
    {
        SearchResponse response;
        if (useIndex)
            response = engine.search(query);
        else
            response = engine.linearSearch(query);
        resultCount = (int)response.results.size();
    }
    clock_t end = clock();

    double totalMs = (double)(end - start) * 1000.0 / CLOCKS_PER_SEC;
    return totalMs / repeats;
}

// Prints one table for the given engine
void compareOn(SearchEngine& engine, vector<string>& queries)
{
    int docs = engine.getDocuments().count();
    int repeats = 2000;
    if (docs >= 100)
        repeats = 200;
    if (docs >= 1000)
        repeats = 20;

    cout << "\nDocuments: " << docs << "   (each search repeated " << repeats << " times)" << endl;
    cout << "----------------------------------------------------------------------" << endl;
    cout << left << setw(22) << "Query" << setw(9) << "Results"
         << setw(15) << "Indexed (ms)" << setw(15) << "Linear (ms)" << "Speed" << endl;
    cout << "----------------------------------------------------------------------" << endl;

    for (int q = 0; q < (int)queries.size(); q++)
    {
        int indexedCount = 0;
        int linearCount = 0;
        double indexedMs = timeSearch(engine, queries[q], true, repeats, indexedCount);
        double linearMs = timeSearch(engine, queries[q], false, repeats, linearCount);

        cout << left << setw(22) << queries[q].substr(0, 20) << setw(9) << indexedCount
             << fixed << setprecision(4) << setw(15) << indexedMs << setw(15) << linearMs;
        if (indexedMs > 0)
            cout << setprecision(1) << (linearMs / indexedMs) << "x faster";
        else
            cout << "index too fast to measure";
        if (indexedCount != linearCount)
            cout << "  (WARNING: different result counts)";
        cout << endl;
        cout.unsetf(ios::fixed);
    }
    cout << "----------------------------------------------------------------------" << endl;
}

void runPerformanceTest(SearchEngine& engine, vector<string>& queries)
{
    vector<Document>& original = engine.getDocuments().getAll();
    if (original.size() == 0)
    {
        cout << "No documents available. Please add a document first." << endl;
        return;
    }

    cout << "\n=== Performance Evaluation: Indexed Search vs Linear Search ===" << endl;
    compareOn(engine, queries);

    // Bigger collections: copy the same documents 10 and 100 times
    int copies[2] = {10, 100};
    for (int c = 0; c < 2; c++)
    {
        vector<Document> bigList;
        int newId = 1;
        for (int copy = 0; copy < copies[c]; copy++)
        {
            for (int i = 0; i < (int)original.size(); i++)
            {
                Document d(newId, original[i].getTitle(), original[i].getDescription(),
                           original[i].getContent(), original[i].getUrl());
                bigList.push_back(d);
                newId++;
            }
        }

        SearchEngine bigEngine;          // has no file, lives only in memory
        bigEngine.loadDocuments(bigList);
        compareOn(bigEngine, queries);
    }

    cout << "\nIndexed search only visits the documents that contain a keyword" << endl;
    cout << "(hash table lookup, O(1) average). Linear search reads every word of" << endl;
    cout << "every document, O(total words), so it gets slower as the collection grows." << endl;
}

#endif
