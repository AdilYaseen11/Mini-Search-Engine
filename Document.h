// Document.h
// Module 10.1: Document Management
// One Document = one web page / resource in our collection.

#ifndef DOCUMENT_H
#define DOCUMENT_H

#include <iostream>
#include <string>
using namespace std;

class Document
{
private:
    int id;
    string title;
    string description;
    string content;
    string url;

public:
    Document()
    {
        id = 0;
        title = "";
        description = "";
        content = "";
        url = "";
    }

    Document(int newId, string newTitle, string newDescription, string newContent, string newUrl)
    {
        id = newId;
        title = newTitle;
        description = newDescription;
        content = newContent;
        url = newUrl;
    }

    int getId()
    {
        return id;
    }

    string getTitle()
    {
        return title;
    }

    string getDescription()
    {
        return description;
    }

    string getContent()
    {
        return content;
    }

    string getUrl()
    {
        return url;
    }

    void display()
    {
        cout << "Document ID : " << id << endl;
        cout << "Title       : " << title << endl;
        cout << "Description : " << description << endl;
        cout << "Content     : " << content << endl;
        cout << "URL         : " << url << endl;
    }
};

#endif
