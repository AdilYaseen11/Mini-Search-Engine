// Trie.h
// TRIE (prefix tree) for AUTOCOMPLETE.
// Every keyword is stored letter by letter. Words with the same start
// share the same path:
//
//   root - p - r - o - g - r - a - m*
//                    |
//                    +- j - e - c - t*       (* = a word ends here)
//
// suggest("pro") walks down p -> r -> o, then collects all words below.

#ifndef TRIE_H
#define TRIE_H

#include <string>
#include <vector>
using namespace std;

const int ALPHABET_SIZE = 38;    // a-z (26) + 0-9 (10) + '+' + '#'

class Suggestion
{
public:
    string word;
    int documentCount;           // in how many documents the word appears
};

class TrieNode
{
public:
    TrieNode* children[ALPHABET_SIZE];
    int documentCount;           // more than 0 means a word ends here

    TrieNode()
    {
        for (int i = 0; i < ALPHABET_SIZE; i++)
            children[i] = NULL;
        documentCount = 0;
    }
};

class Trie
{
private:
    TrieNode* root;

    // Character -> child index (0 to 37). Returns -1 for other characters.
    int getIndex(char ch)
    {
        if (ch >= 'a' && ch <= 'z')
            return ch - 'a';
        if (ch >= '0' && ch <= '9')
            return 26 + (ch - '0');
        if (ch == '+')
            return 36;
        if (ch == '#')
            return 37;
        return -1;
    }

    // Child index -> character
    char getCharacter(int index)
    {
        if (index < 26)
            return 'a' + index;
        if (index < 36)
            return '0' + (index - 26);
        if (index == 36)
            return '+';
        return '#';
    }

    // RECURSION: delete a node and everything below it
    void deleteNode(TrieNode* node)
    {
        if (node == NULL)
            return;
        for (int i = 0; i < ALPHABET_SIZE; i++)
            deleteNode(node->children[i]);
        delete node;
    }

    // RECURSION (depth first): collect every word below "node".
    // "word" holds the letters from the root to this node.
    void collectWords(TrieNode* node, string word, vector<Suggestion>& list)
    {
        if (node->documentCount > 0)
        {
            Suggestion s;
            s.word = word;
            s.documentCount = node->documentCount;
            list.push_back(s);
        }

        for (int i = 0; i < ALPHABET_SIZE; i++)
        {
            if (node->children[i] != NULL)
                collectWords(node->children[i], word + getCharacter(i), list);
        }
    }

    // true if suggestion "a" should come before "b":
    // more documents first, and for equal counts in alphabetical order
    bool comesBefore(Suggestion a, Suggestion b)
    {
        if (a.documentCount != b.documentCount)
            return a.documentCount > b.documentCount;
        return a.word < b.word;
    }

    // INSERTION SORT of the suggestions
    void sortSuggestions(vector<Suggestion>& list)
    {
        for (int i = 1; i < (int)list.size(); i++)
        {
            Suggestion current = list[i];
            int j = i - 1;
            while (j >= 0 && comesBefore(current, list[j]))
            {
                list[j + 1] = list[j];
                j--;
            }
            list[j + 1] = current;
        }
    }

public:
    Trie()
    {
        root = new TrieNode();
    }

    ~Trie()
    {
        deleteNode(root);
    }

    void clear()
    {
        deleteNode(root);
        root = new TrieNode();
    }

    // Add a keyword of one document (call once per document per word)
    void insert(string word)
    {
        TrieNode* current = root;
        for (int i = 0; i < (int)word.length(); i++)
        {
            int index = getIndex(word[i]);
            if (index == -1)
                return;                                  // character not allowed

            if (current->children[index] == NULL)
                current->children[index] = new TrieNode();
            current = current->children[index];
        }
        current->documentCount++;
    }

    // Up to "limit" words that start with prefix (most common first)
    vector<Suggestion> suggest(string prefix, int limit)
    {
        vector<Suggestion> list;
        if (prefix == "")
            return list;

        // 1. Walk down the letters of the prefix
        TrieNode* current = root;
        for (int i = 0; i < (int)prefix.length(); i++)
        {
            int index = getIndex(prefix[i]);
            if (index == -1 || current->children[index] == NULL)
                return list;                             // no word starts like this
            current = current->children[index];
        }

        // 2. Collect all words below, 3. sort, 4. keep only "limit" words
        collectWords(current, prefix, list);
        sortSuggestions(list);
        if ((int)list.size() > limit)
            list.resize(limit);
        return list;
    }
};

#endif
