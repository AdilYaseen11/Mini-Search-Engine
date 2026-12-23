// HashTable.h
// Module 10.4: Indexing (Hash Table + Inverted Index + Linked List)
//
// INVERTED INDEX = for every keyword, the list of documents that contain it.
//
//   table[15] -> "hash" -> NULL
//                  |
//                  docs: [doc 2] -> [doc 7] -> [doc 11] -> NULL
//
// - table[] is an ARRAY of buckets.
// - Each bucket is a LINKED LIST of HashNodes (separate chaining for collisions).
// - Each HashNode has a LINKED LIST of DocNodes (the "posting list").

#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <iostream>
#include <string>
using namespace std;

const int TABLE_SIZE = 101;     // a prime number spreads the keywords better

// Where a word was found in a document
const int IN_TITLE = 1;
const int IN_DESCRIPTION = 2;
const int IN_CONTENT = 3;

// ---------- Node of the posting list (one document) ----------
class DocNode
{
public:
    int docId;
    int titleCount;         // how many times the keyword is in the title
    int descriptionCount;   // ... in the description
    int contentCount;       // ... in the content
    DocNode* next;

    DocNode(int id)
    {
        docId = id;
        titleCount = 0;
        descriptionCount = 0;
        contentCount = 0;
        next = NULL;
    }
};

// ---------- One keyword in the hash table ----------
class HashNode
{
public:
    string keyword;
    DocNode* docHead;       // head of the posting list
    int docCount;           // number of documents in the posting list
    HashNode* next;         // next keyword in the same bucket (chaining)

    HashNode(string word)
    {
        keyword = word;
        docHead = NULL;
        docCount = 0;
        next = NULL;
    }

    // Find the document in the posting list. If it is not there,
    // add a new DocNode at the END of the list.
    DocNode* findOrAddDocument(int docId)
    {
        DocNode* current = docHead;
        DocNode* last = NULL;

        while (current != NULL)
        {
            if (current->docId == docId)
                return current;            // already in the list
            last = current;
            current = current->next;
        }

        DocNode* newNode = new DocNode(docId);
        if (last == NULL)
            docHead = newNode;             // list was empty
        else
            last->next = newNode;
        docCount++;
        return newNode;
    }

    // Prints: doc 2 -> doc 7 -> NULL
    void displayDocuments()
    {
        DocNode* current = docHead;
        while (current != NULL)
        {
            cout << "doc " << current->docId << " -> ";
            current = current->next;
        }
        cout << "NULL" << endl;
    }
};

// ---------- The hash table ----------
class HashTable
{
private:
    HashNode* table[TABLE_SIZE];
    int keywordCount;

public:
    HashTable()
    {
        for (int i = 0; i < TABLE_SIZE; i++)
            table[i] = NULL;
        keywordCount = 0;
    }

    ~HashTable()
    {
        clear();
    }

    // Hash function: hash = (hash * 31 + character) % TABLE_SIZE
    int hashFunction(string key)
    {
        int hash = 0;
        for (int i = 0; i < (int)key.length(); i++)
        {
            hash = (hash * 31 + (unsigned char)key[i]) % TABLE_SIZE;
        }
        return hash;
    }

    // Records that "keyword" appears once in document docId, in the given field.
    void insert(string keyword, int docId, int field)
    {
        int index = hashFunction(keyword);

        // 1. Look for the keyword in its bucket
        HashNode* node = table[index];
        while (node != NULL && node->keyword != keyword)
        {
            node = node->next;
        }

        // 2. Not found: new HashNode at the front of the bucket
        if (node == NULL)
        {
            node = new HashNode(keyword);
            node->next = table[index];
            table[index] = node;
            keywordCount++;
        }

        // 3. Update the document in the posting list
        DocNode* doc = node->findOrAddDocument(docId);
        if (field == IN_TITLE)
            doc->titleCount++;
        else if (field == IN_DESCRIPTION)
            doc->descriptionCount++;
        else
            doc->contentCount++;
    }

    // Returns the HashNode of the keyword, or NULL if it is not in the index
    HashNode* search(string keyword)
    {
        int index = hashFunction(keyword);
        HashNode* node = table[index];

        while (node != NULL)
        {
            if (node->keyword == keyword)
                return node;
            node = node->next;
        }
        return NULL;
    }

    // Deletes every node (used before building the index again)
    void clear()
    {
        for (int i = 0; i < TABLE_SIZE; i++)
        {
            HashNode* node = table[i];
            while (node != NULL)
            {
                DocNode* doc = node->docHead;
                while (doc != NULL)
                {
                    DocNode* nextDoc = doc->next;
                    delete doc;
                    doc = nextDoc;
                }

                HashNode* nextNode = node->next;
                delete node;
                node = nextNode;
            }
            table[i] = NULL;
        }
        keywordCount = 0;
    }

    int getKeywordCount()
    {
        return keywordCount;
    }

    // Length of the longest chain (most keywords in one bucket)
    int getLongestChain()
    {
        int longest = 0;
        for (int i = 0; i < TABLE_SIZE; i++)
        {
            int length = 0;
            HashNode* node = table[i];
            while (node != NULL)
            {
                length++;
                node = node->next;
            }
            if (length > longest)
                longest = length;
        }
        return longest;
    }

    // Prints the first "limit" keywords with their posting lists
    void display(int limit)
    {
        int shown = 0;
        for (int i = 0; i < TABLE_SIZE && shown < limit; i++)
        {
            HashNode* node = table[i];
            while (node != NULL && shown < limit)
            {
                cout << "  bucket " << i << " | " << node->keyword << " : ";
                node->displayDocuments();
                shown++;
                node = node->next;
            }
        }
    }
};

#endif
