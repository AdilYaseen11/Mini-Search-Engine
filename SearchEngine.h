// SearchEngine.h
// Module 10.5: Search
// The main class. It joins all the parts together:
//
//   DocumentManager -> vector of documents + file + binary search
//   Queue           -> documents wait here to be indexed
//   HashTable       -> inverted index (keyword -> linked list of documents)
//   Trie            -> autocomplete
//   MergeSort       -> ranking
//   MaxHeap         -> top-K results
//   HistoryStack    -> search history
//   UndoStack       -> undo last added document
//
// RELEVANCE SCORE, for each keyword of the query:
//   keyword in the title        -> 3 points
//   keyword in the description  -> 2 points
//   each time in the content    -> 1 point (at most 3)
// So one keyword can give at most 8 points.
//   score % = points / (8 x number of keywords) x 100

#ifndef SEARCHENGINE_H
#define SEARCHENGINE_H

#include <iostream>
#include <string>
#include <vector>
#include <ctime>
#include "Document.h"
#include "DocumentManager.h"
#include "TextProcessor.h"
#include "HashTable.h"
#include "Queue.h"
#include "Stack.h"
#include "Trie.h"
#include "SearchResult.h"
#include "MergeSort.h"
#include "MaxHeap.h"
using namespace std;

const int TITLE_POINTS = 3;
const int DESCRIPTION_POINTS = 2;
const int MAX_CONTENT_POINTS = 3;
const int MAX_POINTS_PER_KEYWORD = 8;

class SearchEngine
{
private:
    DocumentManager documents;
    TextProcessor processor;
    HashTable index;
    Trie trie;
    Queue indexingQueue;
    HistoryStack history;
    UndoStack undoStack;

    // ---------------- Indexing ----------------

    // Puts every word of one document into the hash table and the trie
    void indexDocument(int docId)
    {
        int position = documents.binarySearchById(docId);
        if (position == -1)
            return;
        Document& doc = documents.getDocument(position);

        vector<string> words = processor.getWords(doc.getTitle());
        for (int i = 0; i < (int)words.size(); i++)
            index.insert(words[i], docId, IN_TITLE);

        words = processor.getWords(doc.getDescription());
        for (int i = 0; i < (int)words.size(); i++)
            index.insert(words[i], docId, IN_DESCRIPTION);

        words = processor.getWords(doc.getContent());
        for (int i = 0; i < (int)words.size(); i++)
            index.insert(words[i], docId, IN_CONTENT);

        // each different keyword goes into the trie once per document
        string allText = doc.getTitle() + " " + doc.getDescription() + " " + doc.getContent();
        vector<string> keywords = processor.getKeywords(allText);
        for (int i = 0; i < (int)keywords.size(); i++)
            trie.insert(keywords[i]);
    }

    // Takes document IDs out of the queue (FIFO) and indexes them
    void processQueue(bool showSteps)
    {
        while (indexingQueue.isEmpty() == false)
        {
            int docId = indexingQueue.dequeue();
            indexDocument(docId);
            if (showSteps)
                cout << "  Dequeued document " << docId << " -> indexed ("
                     << indexingQueue.size() << " left in queue)" << endl;
        }
    }

    // ---------------- Scoring ----------------

    int keywordPoints(int titleCount, int descriptionCount, int contentCount)
    {
        int points = 0;
        if (titleCount > 0)
            points = points + TITLE_POINTS;
        if (descriptionCount > 0)
            points = points + DESCRIPTION_POINTS;
        if (contentCount > MAX_CONTENT_POINTS)
            points = points + MAX_CONTENT_POINTS;
        else
            points = points + contentCount;
        return points;
    }

    SearchResult makeResult(Document& doc, int points, int matched, int keywordCount)
    {
        SearchResult result;
        result.docId = doc.getId();
        result.title = doc.getTitle();
        result.url = doc.getUrl();
        if (doc.getDescription() != "")
            result.description = doc.getDescription();
        else
            result.description = doc.getContent();

        int maxPoints = MAX_POINTS_PER_KEYWORD * keywordCount;
        result.score = (points * 100 + maxPoints / 2) / maxPoints;   // rounded percent
        if (result.score < 1)
            result.score = 1;
        result.matchedKeywords = matched;
        return result;
    }

    // ---------------- Search helpers ----------------

    // Checks the query. Returns false (with a message) if we cannot search.
    bool checkQuery(string query, SearchResponse& response)
    {
        if (documents.count() == 0)
        {
            response.status = STATUS_NO_DOCUMENTS;
            response.message = "No documents available. Please add a document first.";
            return false;
        }
        if (processor.trim(processor.normalize(query)) == "")
        {
            response.status = STATUS_EMPTY_QUERY;
            response.message = "Please enter a keyword to search.";
            return false;
        }
        response.keywords = processor.getKeywords(query);
        if (response.keywords.size() == 0)
        {
            response.status = STATUS_ONLY_STOPWORDS;
            response.message = "Your search only has common words like \"the\" or \"and\". "
                               "Please enter a more specific keyword.";
            return false;
        }
        return true;
    }

    // Sorts the results with Merge Sort and writes the message
    void rankResults(string query, SearchResponse& response)
    {
        int count = (int)response.results.size();
        response.unsorted = response.results;     // keep a copy to show "before sorting"
        if (count > 1)
            mergeSort(response.results, 0, count - 1);

        response.total = count;
        if (count == 0)
        {
            response.status = STATUS_NO_RESULTS;
            response.message = "No Results Found for \"" + query + "\".";
        }
        else
        {
            response.status = STATUS_OK;
            response.message = "Matching documents found: " + numberToText(count);
        }
    }

public:
    SearchEngine()
    {
    }

    void setFilePath(string path)
    {
        documents.setFilePath(path);
    }

    // Loads the file and builds the index. Returns false if the file is missing.
    bool initialize(int& skippedLines)
    {
        bool ok = documents.loadFromFile(skippedLines);
        buildIndex(false);
        return ok;
    }

    // Used by the performance test
    void loadDocuments(vector<Document>& list)
    {
        documents.setDocuments(list);
        buildIndex(false);
    }

    // Builds the whole index again: every document goes through the queue
    void buildIndex(bool showSteps)
    {
        index.clear();
        trie.clear();

        for (int i = 0; i < documents.count(); i++)
            indexingQueue.enqueue(documents.getDocument(i).getId());

        if (showSteps)
        {
            cout << "Queue: " << indexingQueue.size() << " documents waiting to be indexed." << endl;
            indexingQueue.display();
        }
        processQueue(showSteps);
    }

    // ---------------- INDEXED SEARCH (uses the hash table) ----------------
    SearchResponse search(string query)
    {
        SearchResponse response;
        if (checkQuery(query, response) == false)
            return response;

        clock_t start = clock();

        int n = documents.count();
        vector<int> points(n, 0);      // points[i] = points of document at position i
        vector<int> matched(n, 0);     // matched[i] = keywords found in it

        for (int k = 0; k < (int)response.keywords.size(); k++)
        {
            HashNode* node = index.search(response.keywords[k]);   // O(1) average
            if (node == NULL)
                continue;                                          // keyword in no document

            // walk the posting list (linked list)
            DocNode* doc = node->docHead;
            while (doc != NULL)
            {
                int position = documents.binarySearchById(doc->docId);
                if (position != -1)
                {
                    points[position] += keywordPoints(doc->titleCount, doc->descriptionCount, doc->contentCount);
                    matched[position]++;
                }
                doc = doc->next;
            }
        }

        int keywordCount = (int)response.keywords.size();
        for (int i = 0; i < n; i++)
        {
            if (matched[i] > 0)
                response.results.push_back(makeResult(documents.getDocument(i), points[i], matched[i], keywordCount));
        }

        rankResults(query, response);
        response.seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
        return response;
    }

    // ---------------- LINEAR SEARCH (no index, reads every word) ----------------
    // Gives the same results as search(). Used only to compare the speed.
    SearchResponse linearSearch(string query)
    {
        SearchResponse response;
        if (checkQuery(query, response) == false)
            return response;

        clock_t start = clock();
        int keywordCount = (int)response.keywords.size();

        for (int i = 0; i < documents.count(); i++)
        {
            Document& doc = documents.getDocument(i);
            vector<string> titleWords = processor.getWords(doc.getTitle());
            vector<string> descriptionWords = processor.getWords(doc.getDescription());
            vector<string> contentWords = processor.getWords(doc.getContent());

            int points = 0;
            int matched = 0;
            for (int k = 0; k < keywordCount; k++)
            {
                string keyword = response.keywords[k];
                int t = countWord(titleWords, keyword);
                int d = countWord(descriptionWords, keyword);
                int c = countWord(contentWords, keyword);
                if (t + d + c > 0)
                {
                    points += keywordPoints(t, d, c);
                    matched++;
                }
            }
            if (matched > 0)
                response.results.push_back(makeResult(doc, points, matched, keywordCount));
        }

        rankResults(query, response);
        response.seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
        return response;
    }

    // How many times "word" is in the list (linear search)
    int countWord(vector<string>& words, string word)
    {
        int count = 0;
        for (int i = 0; i < (int)words.size(); i++)
        {
            if (words[i] == word)
                count++;
        }
        return count;
    }

    // ---------------- TOP-K (Max Heap / Priority Queue) ----------------
    // Keeps only the best k results. k = 0 means keep all.
    void keepTopK(SearchResponse& response, int k)
    {
        if (response.status != STATUS_OK || k <= 0)
            return;

        MaxHeap heap;
        for (int i = 0; i < (int)response.results.size(); i++)
            heap.insert(response.results[i]);

        vector<SearchResult> top;
        while (heap.isEmpty() == false && (int)top.size() < k)
            top.push_back(heap.deleteMax());

        response.results = top;
    }

    // ---------------- Add document / Undo ----------------
    int addDocument(string title, string description, string content, string url, string& message)
    {
        int id = documents.addDocument(title, description, content, url, message);
        if (id > 0)
        {
            indexingQueue.enqueue(id);   // new document joins the queue
            processQueue(false);
            undoStack.push(id);          // remember it for Undo
        }
        return id;
    }

    int undoCount()
    {
        return undoStack.size();
    }

    // Removes the last added document. Returns its ID, or -1.
    int undoLastAdd(string& message)
    {
        if (undoStack.isEmpty())
        {
            message = "Nothing to undo. No document was added in this session.";
            return -1;
        }

        int id = undoStack.pop();
        if (documents.removeDocument(id) == false)
        {
            message = "Could not undo: document not found.";
            return -1;
        }

        buildIndex(false);              // the removed document must leave the index
        message = "Undo done! Removed document " + numberToText(id) + ".";
        return id;
    }

    // ---------------- Search history ----------------
    void recordSearch(string query)
    {
        query = processor.trim(query);
        if (query != "")
            history.push(query);
    }

    // Newest first, at most "limit" searches
    vector<string> getHistory(int limit)
    {
        vector<string> list;
        for (int i = 0; i < history.size() && i < limit; i++)
            list.push_back(history.getFromTop(i));
        return list;
    }

    void displayHistory()
    {
        history.display();
    }

    // ---------------- Autocomplete ----------------
    // Only the last word being typed is completed: "data stru" -> "stru"
    vector<Suggestion> suggest(string text, int limit)
    {
        string clean = processor.trim(processor.normalize(text));

        // walk back from the end until we reach a space
        int start = (int)clean.length() - 1;
        while (start >= 0 && clean[start] != ' ')
            start--;
        string lastWord = clean.substr(start + 1);

        return trie.suggest(lastWord, limit);
    }

    // ---------------- Getters ----------------
    DocumentManager& getDocuments()
    {
        return documents;
    }

    HashTable& getIndex()
    {
        return index;
    }

    TextProcessor& getProcessor()
    {
        return processor;
    }

    // Converts a number to text, e.g. 25 -> "25"
    string numberToText(int number)
    {
        if (number == 0)
            return "0";

        bool negative = number < 0;
        if (negative)
            number = -number;

        string text = "";
        while (number > 0)
        {
            char digit = '0' + (number % 10);
            text = digit + text;
            number = number / 10;
        }
        if (negative)
            text = "-" + text;
        return text;
    }
};

#endif
