// WebServer.h
// Modules 10.7 + 10.8: Frontend and Backend Integration
//
// The browser (web/index.html + script.js) sends requests to this C++ server.
// The server runs the search in C++ and sends back the answer as JSON text.
//
//   GET  /                     -> the web page (files in the web folder)
//   GET  /search?q=c++&top=3   -> search results (top=0 means all)
//   GET  /suggest?prefix=pro   -> autocomplete words from the Trie
//   GET  /history              -> recent searches from the Stack
//   GET  /documents            -> all documents
//   POST /add                  -> add a new document
//
// cpp-httplib (lib/httplib.h) does the networking part for us.
// We only write one simple function for each address.

#ifndef WEBSERVER_H
#define WEBSERVER_H

#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <cstdlib>
#include <mutex>
#include "lib/httplib.h"
#include "SearchEngine.h"
using namespace std;

// The engine that the handler functions use (set in startWebServer)
SearchEngine* webEngine = NULL;

// The server can answer several browser requests at the same time.
// This lock makes sure only one request uses the engine at a time.
mutex engineLock;

// ---------------- Small helpers to build JSON text ----------------

// Number -> text (works for int and double)
string intToText(int number)
{
    stringstream ss;
    ss << number;
    return ss.str();
}

string doubleToText(double number)
{
    stringstream ss;
    ss << fixed << number;
    return ss.str();
}

// Makes text safe to put inside "..." in JSON
string escapeJson(string text)
{
    string result = "";
    for (int i = 0; i < (int)text.length(); i++)
    {
        char ch = text[i];
        if (ch == '"')
            result = result + "\\\"";
        else if (ch == '\\')
            result = result + "\\\\";
        else if (ch == '\n')
            result = result + "\\n";
        else if (ch == '\r')
            result = result + "\\r";
        else if (ch == '\t')
            result = result + "\\t";
        else if (ch >= 0 && ch < 32)
            result = result + " ";      // other control characters
        else
            result = result + ch;
    }
    return result;
}

// "text" -> "\"text\"" (adds quotes)
string jsonString(string text)
{
    return "\"" + escapeJson(text) + "\"";
}

// Reads a parameter from the request, or "" if it is missing
string getParameter(const httplib::Request& request, string name)
{
    if (request.has_param(name))
        return request.get_param_value(name);
    return "";
}

string statusToText(int status)
{
    if (status == STATUS_OK)
        return "ok";
    if (status == STATUS_EMPTY_QUERY)
        return "empty_query";
    if (status == STATUS_ONLY_STOPWORDS)
        return "only_common_words";
    if (status == STATUS_NO_RESULTS)
        return "no_results";
    return "no_documents";
}

// ---------------- Handler functions (one per address) ----------------

// GET /search?q=...&top=...
void handleSearch(const httplib::Request& request, httplib::Response& reply)
{
    string query = getParameter(request, "q");
    int top = atoi(getParameter(request, "top").c_str());
    cout << "\nReceived request: /search?q=" << query << endl;

    engineLock.lock();
    webEngine->recordSearch(query);                     // push on history stack
    SearchResponse response = webEngine->search(query);
    webEngine->keepTopK(response, top);                 // max heap (if top > 0)
    engineLock.unlock();

    // Build the JSON answer
    string json = "{";
    json += "\"query\": " + jsonString(query) + ", ";
    json += "\"status\": " + jsonString(statusToText(response.status)) + ", ";
    json += "\"message\": " + jsonString(response.message) + ", ";

    json += "\"keywords\": [";
    for (int i = 0; i < (int)response.keywords.size(); i++)
    {
        if (i > 0)
            json += ", ";
        json += jsonString(response.keywords[i]);
    }
    json += "], ";

    json += "\"count\": " + intToText((int)response.results.size()) + ", ";
    json += "\"total\": " + intToText(response.total) + ", ";
    json += "\"seconds\": " + doubleToText(response.seconds) + ", ";

    json += "\"results\": [";
    for (int i = 0; i < (int)response.results.size(); i++)
    {
        SearchResult r = response.results[i];
        if (i > 0)
            json += ", ";
        json += "{\"id\": " + intToText(r.docId);
        json += ", \"title\": " + jsonString(r.title);
        json += ", \"description\": " + jsonString(r.description);
        json += ", \"url\": " + jsonString(r.url);
        json += ", \"score\": " + intToText(r.score) + "}";
    }
    json += "]}";

    reply.set_content(json, "application/json");
    cout << "Sent " << response.results.size() << " result(s)." << endl;
}

// GET /suggest?prefix=...
void handleSuggest(const httplib::Request& request, httplib::Response& reply)
{
    string prefix = getParameter(request, "prefix");

    engineLock.lock();
    vector<Suggestion> list = webEngine->suggest(prefix, 6);
    engineLock.unlock();

    string json = "{\"prefix\": " + jsonString(prefix) + ", \"suggestions\": [";
    for (int i = 0; i < (int)list.size(); i++)
    {
        if (i > 0)
            json += ", ";
        json += "{\"word\": " + jsonString(list[i].word);
        json += ", \"documents\": " + intToText(list[i].documentCount) + "}";
    }
    json += "]}";

    reply.set_content(json, "application/json");
}

// GET /history
void handleHistory(const httplib::Request& request, httplib::Response& reply)
{
    engineLock.lock();
    vector<string> list = webEngine->getHistory(6);     // newest first
    engineLock.unlock();

    string json = "{\"history\": [";
    for (int i = 0; i < (int)list.size(); i++)
    {
        if (i > 0)
            json += ", ";
        json += jsonString(list[i]);
    }
    json += "]}";

    reply.set_content(json, "application/json");
}

// GET /documents
void handleDocuments(const httplib::Request& request, httplib::Response& reply)
{
    engineLock.lock();
    DocumentManager& manager = webEngine->getDocuments();
    string json = "{\"count\": " + intToText(manager.count()) + ", \"documents\": [";
    for (int i = 0; i < manager.count(); i++)
    {
        Document& doc = manager.getDocument(i);
        if (i > 0)
            json += ", ";
        json += "{\"id\": " + intToText(doc.getId());
        json += ", \"title\": " + jsonString(doc.getTitle());
        json += ", \"description\": " + jsonString(doc.getDescription());
        json += ", \"url\": " + jsonString(doc.getUrl()) + "}";
    }
    json += "]}";
    engineLock.unlock();

    reply.set_content(json, "application/json");
}

// POST /add   (form fields: title, description, content, url)
void handleAdd(const httplib::Request& request, httplib::Response& reply)
{
    cout << "\nReceived request: /add" << endl;
    string title = getParameter(request, "title");
    string description = getParameter(request, "description");
    string content = getParameter(request, "content");
    string url = getParameter(request, "url");

    string message;
    engineLock.lock();
    int id = webEngine->addDocument(title, description, content, url, message);
    engineLock.unlock();

    string json;
    if (id > 0)
    {
        json = "{\"success\": true, \"id\": " + intToText(id) + ", \"message\": " + jsonString(message) + "}";
        cout << "Document added. [Document ID: " << id << "]" << endl;
    }
    else
    {
        json = "{\"success\": false, \"message\": " + jsonString(message) + "}";
        reply.status = 400;
        cout << "Error: " << message << endl;
    }
    reply.set_content(json, "application/json");
}

// ---------------- Start the server ----------------
// Runs until the program is closed (Ctrl+C).
void startWebServer(SearchEngine& engine, int port, string webFolder)
{
    webEngine = &engine;
    httplib::Server server;

    // serve index.html, style.css and script.js from the web folder
    if (server.set_mount_point("/", webFolder) == false)
    {
        cout << "Error: web folder not found: " << webFolder << endl;
        return;
    }

    // connect each address to its function
    server.Get("/search", handleSearch);
    server.Get("/suggest", handleSuggest);
    server.Get("/history", handleHistory);
    server.Get("/documents", handleDocuments);
    server.Post("/add", handleAdd);

    cout << "Starting HTTP server on port " << port << "..." << endl;
    cout << "Open http://localhost:" << port << " in your browser." << endl;
    cout << "Press Ctrl+C to stop the server." << endl;

    if (server.listen("127.0.0.1", port) == false)
    {
        cout << "Error: could not start the server on port " << port
             << ". Is another program using it?" << endl;
    }
}

#endif
