// SearchResult.h
// Simple classes that hold search results.

#ifndef SEARCHRESULT_H
#define SEARCHRESULT_H

#include <string>
#include <vector>
using namespace std;

// One matching document
class SearchResult
{
public:
    int docId;
    string title;
    string description;
    string url;
    int score;              // relevance in percent (1 to 100)
    int matchedKeywords;    // how many query keywords were found

    SearchResult()
    {
        docId = 0;
        score = 0;
        matchedKeywords = 0;
    }
};

// Search status codes
const int STATUS_OK = 0;
const int STATUS_EMPTY_QUERY = 1;
const int STATUS_ONLY_STOPWORDS = 2;
const int STATUS_NO_RESULTS = 3;
const int STATUS_NO_DOCUMENTS = 4;

// Everything a search returns
class SearchResponse
{
public:
    int status;
    string message;              // ready to show to the user
    vector<string> keywords;     // the keywords that were searched
    vector<SearchResult> results;    // sorted by score (Merge Sort)
    vector<SearchResult> unsorted;   // same results before sorting
    int total;                   // number of matches before Top-K
    double seconds;              // time taken

    SearchResponse()
    {
        status = STATUS_OK;
        message = "";
        total = 0;
        seconds = 0;
    }
};

#endif
