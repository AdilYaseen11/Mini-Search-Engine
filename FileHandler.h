#ifndef FILEHANDLER_H
#define FILEHANDLER_H

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdlib>
#include "Document.h"
#include "TextProcessor.h"
using namespace std;

class FileHandler
{
private:
    string filePath;
    TextProcessor processor;

    string readField(string line, int& position)
    {
        string field = "";
        int length = (int)line.length();

        if (position < length && line[position] == '"')
        {
            position++;
            while (position < length)
            {
                if (line[position] == '"' && position + 1 < length && line[position + 1] == '"')
                {
                    field = field + '"';
                    position = position + 2;
                }
                else if (line[position] == '"')
                {
                    position++;
                    break;
                }
                else
                {
                    field = field + line[position];
                    position++;
                }
            }
            while (position < length && line[position] != ',')
                position++;
        }
        else
        {
            while (position < length && line[position] != ',')
            {
                field = field + line[position];
                position++;
            }
        }

        position++;
        return processor.trim(field);
    }

    string makeSafeField(string text)
    {
        bool needQuotes = false;
        for (int i = 0; i < (int)text.length(); i++)
        {
            if (text[i] == ',' || text[i] == '"')
                needQuotes = true;
        }
        if (needQuotes == false)
            return text;

        string result = "\"";
        for (int i = 0; i < (int)text.length(); i++)
        {
            if (text[i] == '"')
                result = result + "\"\"";
            else
                result = result + text[i];
        }
        result = result + "\"";
        return result;
    }

public:
    FileHandler()
    {
        filePath = "";
    }

    void setFilePath(string path)
    {
        filePath = path;
    }

    bool loadDocuments(vector<Document>& documents, int& skippedLines)
    {
        documents.clear();
        skippedLines = 0;

        ifstream file(filePath.c_str());
        if (!file)
        {
            return false;
        }

        string line;
        while (getline(file, line))
        {
            line = processor.trim(line);
            if (line == "" || line[0] == '#')
                continue;

            int position = 0;
            string idText = readField(line, position);
            string title = readField(line, position);
            string description = readField(line, position);
            string url = readField(line, position);
            string content = "";
            if (position < (int)line.length())
                content = processor.trim(line.substr(position));

            int id = atoi(idText.c_str());
            if (id <= 0 || title == "")
            {
                skippedLines++;
                continue;
            }

            Document doc(id, title, description, content, url);
            documents.push_back(doc);
        }

        file.close();
        return true;
    }

    bool saveDocuments(vector<Document>& documents)
    {
        ofstream file(filePath.c_str());
        if (!file)
        {
            return false;
        }

        file << "# Mini Search Engine documents" << endl;
        file << "# id,title,description,url,content" << endl;

        for (int i = 0; i < (int)documents.size(); i++)
        {
            file << documents[i].getId() << ","
                 << makeSafeField(documents[i].getTitle()) << ","
                 << makeSafeField(documents[i].getDescription()) << ","
                 << makeSafeField(documents[i].getUrl()) << ","
                 << documents[i].getContent() << endl;
        }

        file.close();
        return true;
    }
};

#endif
