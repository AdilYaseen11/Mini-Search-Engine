// server.cpp
// WEBSITE program. It loads the documents, builds the index and starts
// the web server. Then open http://127.0.0.1:8080 in the browser.
//
// It uses the same classes as main.cpp. Only WebServer.h is extra.
// Build (w64devkit or any new g++):
//   g++ -std=c++11 -O2 -o search_server.exe server.cpp -lws2_32 -static

#include <iostream>
#include <string>
#include "SearchEngine.h"
#include "WebServer.h"
using namespace std;

int main()
{
    SearchEngine engine;
    engine.setFilePath("data/documents.txt");

    int skipped = 0;
    if (engine.initialize(skipped) == false)
    {
        cout << "Error: file not found: data/documents.txt" << endl;
        cout << "Starting with an empty collection." << endl;
    }
    else
    {
        cout << "Loaded " << engine.getDocuments().count() << " documents. Index has "
             << engine.getIndex().getKeywordCount() << " keywords." << endl;
    }

    startWebServer(engine, 8080, "web");
    return 0;
}
