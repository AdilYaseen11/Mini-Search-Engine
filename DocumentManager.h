#ifndef DOCUMENTMANAGER_H
#define DOCUMENTMANAGER_H

#include <iostream>
#include <string>
#include <vector>
#include "Document.h"
#include "FileHandler.h"
#include "TextProcessor.h"
using namespace std;

class DocumentManager
{
private:
    vector<Document> documents;
    FileHandler fileHandler;
    TextProcessor processor;
    int nextId;

    void sortById()
    {
        for (int i = 1; i < (int)documents.size(); i++)
        {
            Document current = documents[i];
            int j = i - 1;
            while (j >= 0 && documents[j].getId() > current.getId())
            {
                documents[j + 1] = documents[j];
                j--;
            }
            documents[j + 1] = current;
        }
    }

    bool startsWith(string text, string start)
    {
        if (text.length() < start.length())
            return false;
        return text.substr(0, start.length()) == start;
    }

public:
    DocumentManager()
    {
        nextId = 1;
    }

    void setFilePath(string filePath)
    {
        fileHandler.setFilePath(filePath);
    }

    bool loadFromFile(int& skippedLines)
    {
        bool ok = fileHandler.loadDocuments(documents, skippedLines);
        sortById();

        nextId = 1;
        for (int i = 0; i < (int)documents.size(); i++)
        {
            if (documents[i].getId() >= nextId)
                nextId = documents[i].getId() + 1;
        }
        return ok;
    }

    void setDocuments(vector<Document>& list)
    {
        documents = list;
        nextId = (int)documents.size() + 1;
    }

    int addDocument(string title, string description, string content, string url, string& message)
    {
        title = processor.trim(title);
        description = processor.trim(description);
        content = processor.trim(content);
        url = processor.trim(url);

        if (title == "")
        {
            message = "Title cannot be empty.";
            return -1;
        }
        if (description == "")
        {
            message = "Description cannot be empty.";
            return -1;
        }
        if (url == "")
        {
            message = "URL cannot be empty.";
            return -1;
        }
        if (startsWith(url, "http://") == false && startsWith(url, "https://") == false)
        {
            message = "URL must start with http:// or https://";
            return -1;
        }
        if (url.find(' ') != string::npos)
        {
            message = "URL cannot contain spaces.";
            return -1;
        }

        int id = nextId;
        nextId++;
        Document doc(id, title, description, content, url);
        documents.push_back(doc);

        if (fileHandler.saveDocuments(documents))
            message = "Document added successfully!";
        else
            message = "Document added, but the file could not be saved.";
        return id;
    }

    bool removeDocument(int id)
    {
        int position = binarySearchById(id);
        if (position == -1)
            return false;

        documents.erase(documents.begin() + position);
        fileHandler.saveDocuments(documents);
        return true;
    }

    int binarySearchById(int id, int& steps, bool showSteps)
    {
        int low = 0;
        int high = (int)documents.size() - 1;
        steps = 0;

        while (low <= high)
        {
            int mid = (low + high) / 2;
            int midId = documents[mid].getId();
            steps++;

            if (showSteps)
                cout << "  Step " << steps << ": low=" << low << " high=" << high
                     << " mid=" << mid << " (id " << midId << ")";

            if (midId == id)
            {
                if (showSteps)
                    cout << " -> found!" << endl;
                return mid;
            }
            else if (midId < id)
            {
                if (showSteps)
                    cout << " -> go right" << endl;
                low = mid + 1;
            }
            else
            {
                if (showSteps)
                    cout << " -> go left" << endl;
                high = mid - 1;
            }
        }
        return -1;
    }

    int binarySearchById(int id)
    {
        int steps = 0;
        return binarySearchById(id, steps, false);
    }

    int linearSearchById(int id, int& steps)
    {
        steps = 0;
        for (int i = 0; i < (int)documents.size(); i++)
        {
            steps++;
            if (documents[i].getId() == id)
                return i;
        }
        return -1;
    }

    int count()
    {
        return (int)documents.size();
    }

    Document& getDocument(int position)
    {
        return documents[position];
    }

    vector<Document>& getAll()
    {
        return documents;
    }

    void displayAll()
    {
        cout << "\n------ View All Documents ------" << endl;
        if (documents.size() == 0)
        {
            cout << "No documents found. Add a document first." << endl;
            return;
        }
        for (int i = 0; i < (int)documents.size(); i++)
        {
            cout << documents[i].getId() << ". " << documents[i].getTitle()
                 << "   (" << documents[i].getUrl() << ")" << endl;
        }
        cout << "Total Documents: " << documents.size() << endl;
    }
};

#endif
