// TextProcessor.h
// Module 10.3: Text Processing
// Cleans text so that "Hash", "hash," and "HASH" all become "hash".
// The same steps are used for documents and for the user's query.

#ifndef TEXTPROCESSOR_H
#define TEXTPROCESSOR_H

#include <string>
#include <vector>
using namespace std;

const int STOP_WORD_COUNT = 29;

class TextProcessor
{
private:
    // Very common words. They are in almost every document, so we skip them.
    string stopWords[STOP_WORD_COUNT];

public:
    TextProcessor()
    {
        string list[STOP_WORD_COUNT] = {
            "a", "an", "and", "are", "as", "at", "be", "by", "for", "from",
            "in", "into", "is", "it", "its", "of", "on", "or", "that", "the",
            "this", "to", "was", "were", "with", "http", "https", "www", "com"
        };
        for (int i = 0; i < STOP_WORD_COUNT; i++)
        {
            stopWords[i] = list[i];
        }
    }

    // A word can have letters, digits, '+' and '#' (so "c++" and "c#" stay words).
    bool isWordCharacter(char ch)
    {
        if (ch >= 'a' && ch <= 'z')
            return true;
        if (ch >= '0' && ch <= '9')
            return true;
        if (ch == '+' || ch == '#')
            return true;
        return false;
    }

    // Step 1 (normalization): capital letters become small letters,
    // punctuation becomes a space.
    string normalize(string text)
    {
        string result = text;
        for (int i = 0; i < (int)result.length(); i++)
        {
            char ch = result[i];
            if (ch >= 'A' && ch <= 'Z')
            {
                result[i] = ch + 32;          // 'A' (65) -> 'a' (97)
            }
            else if (isWordCharacter(ch) == false)
            {
                result[i] = ' ';
            }
        }
        return result;
    }

    // Linear search in the stop word array
    bool isStopWord(string word)
    {
        for (int i = 0; i < STOP_WORD_COUNT; i++)
        {
            if (stopWords[i] == word)
                return true;
        }
        return false;
    }

    // "++" or "#" alone is not a real word
    bool hasLetterOrDigit(string word)
    {
        for (int i = 0; i < (int)word.length(); i++)
        {
            char ch = word[i];
            if ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9'))
                return true;
        }
        return false;
    }

    // Step 2: break the text into words (repeated words are kept).
    // Example: "Learn C++, learn DSA!" -> learn, c++, learn, dsa
    vector<string> getWords(string text)
    {
        vector<string> words;
        string clean = normalize(text) + " ";   // extra space saves the last word
        string current = "";

        for (int i = 0; i < (int)clean.length(); i++)
        {
            if (clean[i] != ' ')
            {
                current = current + clean[i];
            }
            else
            {
                if (current != "" && hasLetterOrDigit(current) && isStopWord(current) == false)
                {
                    words.push_back(current);
                }
                current = "";
            }
        }
        return words;
    }

    // Step 3: keywords = words without repeats.
    // Example: learn, c++, learn, dsa -> learn, c++, dsa
    vector<string> getKeywords(string text)
    {
        vector<string> all = getWords(text);
        vector<string> unique;

        for (int i = 0; i < (int)all.size(); i++)
        {
            bool alreadyAdded = false;
            for (int j = 0; j < (int)unique.size(); j++)
            {
                if (unique[j] == all[i])
                {
                    alreadyAdded = true;
                    break;
                }
            }
            if (alreadyAdded == false)
            {
                unique.push_back(all[i]);
            }
        }
        return unique;
    }

    // Remove spaces from the start and end of a string
    string trim(string text)
    {
        int start = 0;
        int end = (int)text.length() - 1;

        while (start <= end && (text[start] == ' ' || text[start] == '\t' || text[start] == '\r' || text[start] == '\n'))
            start++;
        while (end >= start && (text[end] == ' ' || text[end] == '\t' || text[end] == '\r' || text[end] == '\n'))
            end--;

        if (start > end)
            return "";
        return text.substr(start, end - start + 1);
    }
};

#endif
