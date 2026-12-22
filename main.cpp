// main.cpp
// Mini Search Engine - DSA Lab Project
//
// CONSOLE program (menu). Works in Dev-C++: open main.cpp and press F11.
// The website is a separate small program: server.cpp (see README.md).

#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
#include "SearchEngine.h"
#include "Performance.h"
using namespace std;

const string DATA_FILE = "data/documents.txt";

// ---------------- Input helpers ----------------

string readLine(string message)
{
    cout << message;
    string line;
    if (!getline(cin, line))
        return "";
    return line;
}

void printTitle(string text)
{
    cout << "\n========== " << text << " ==========" << endl;
}

// Prints the search results (title, description, URL, score)
void printResults(SearchResponse& response)
{
    for (int i = 0; i < (int)response.results.size(); i++)
    {
        SearchResult r = response.results[i];
        cout << (i + 1) << ". " << r.title << "   (Relevance: " << r.score << "%)" << endl;
        cout << "   " << r.description << endl;
        cout << "   " << r.url << endl;
    }
}

// ---------------- 1. Document Management ----------------

void addDocumentScreen(SearchEngine& engine)
{
    string title = readLine("Enter Document Title: ");
    string description = readLine("Enter Description: ");
    string content = readLine("Enter Content (optional): ");
    string url = readLine("Enter URL: ");

    string message;
    int id = engine.addDocument(title, description, content, url, message);
    if (id > 0)
        cout << "\n" << message << "\n[Document ID: " << id << "]" << endl;
    else
        cout << "\nError: " << message << endl;
}

void searchScreen(SearchEngine& engine)
{
    printTitle("Search Module");
    string query = readLine("Enter your search query: ");

    engine.recordSearch(query);                 // push on the history stack
    SearchResponse response = engine.search(query);

    cout << "\n" << response.message << endl;
    if (response.status == STATUS_OK)
    {
        printResults(response);
        cout << "Search completed in " << response.seconds << " seconds." << endl;
    }
}

void documentMenu(SearchEngine& engine)
{
    string choice = "";
    while (choice != "4" && cin)
    {
        printTitle("Document Management - Add / View Documents");
        cout << "1. Add Document" << endl;
        cout << "2. View All Documents" << endl;
        cout << "3. Search Documents" << endl;
        cout << "4. Back to Main Menu" << endl;
        choice = readLine("Enter your choice: ");

        if (choice == "1")
            addDocumentScreen(engine);
        else if (choice == "2")
            engine.getDocuments().displayAll();
        else if (choice == "3")
            searchScreen(engine);
        else if (choice != "4")
            cout << "Invalid choice. Please enter 1 to 4." << endl;
    }
}

// ---------------- 2. File Handling ----------------

void fileScreen(SearchEngine& engine)
{
    printTitle("File Handling - Load Data");
    cout << "Reading documents from file: " << DATA_FILE << endl;

    int skipped = 0;
    if (engine.initialize(skipped) == false)
    {
        cout << "Error: file not found: " << DATA_FILE << endl;
        cout << "A new file will be created when you add a document." << endl;
        return;
    }

    cout << "Documents loaded successfully!" << endl;
    if (skipped > 0)
        cout << skipped << " invalid line(s) were skipped." << endl;
    engine.getDocuments().displayAll();
}

// ---------------- 3. Text Processing ----------------

void textScreen(SearchEngine& engine)
{
    printTitle("Text Processing - Example");
    string text = readLine("Enter text (or press Enter to use document 1): ");

    if (text == "")
    {
        if (engine.getDocuments().count() == 0)
        {
            cout << "No documents available." << endl;
            return;
        }
        Document& doc = engine.getDocuments().getDocument(0);
        text = doc.getTitle() + ". " + doc.getDescription();
    }

    TextProcessor& processor = engine.getProcessor();
    cout << "\nOriginal Text:\n" << text << endl;
    cout << "\nAfter Normalization:\n" << processor.normalize(text) << endl;

    vector<string> keywords = processor.getKeywords(text);
    cout << "\nExtracted Keywords:" << endl;
    for (int i = 0; i < (int)keywords.size(); i++)
        cout << "  " << (i + 1) << ". " << keywords[i] << endl;
}

// ---------------- 4. Indexing ----------------

void indexScreen(SearchEngine& engine)
{
    printTitle("Indexing - Inverted Index (Hash Table)");
    cout << "Building inverted index..." << endl;
    engine.buildIndex(true);                    // shows the queue steps

    HashTable& index = engine.getIndex();
    cout << "Index built successfully!" << endl;
    cout << "Buckets: " << TABLE_SIZE << ", keywords: " << index.getKeywordCount()
         << ", longest chain: " << index.getLongestChain() << endl;

    cout << "\nSample of the index (bucket | keyword : posting list):" << endl;
    index.display(15);

    string word = readLine("\nLook up a keyword (or press Enter to go back): ");
    while (word != "")
    {
        vector<string> keywords = engine.getProcessor().getKeywords(word);
        HashNode* node = NULL;
        if (keywords.size() > 0)
            node = index.search(keywords[0]);

        if (node == NULL)
        {
            cout << "\"" << word << "\" is not in the index." << endl;
        }
        else
        {
            cout << "\"" << node->keyword << "\" (bucket " << index.hashFunction(node->keyword)
                 << ") is in: ";
            node->displayDocuments();
        }
        word = readLine("Look up a keyword (or press Enter to go back): ");
    }
}

// ---------------- 6. Ranking and Sorting ----------------

void rankingScreen(SearchEngine& engine)
{
    printTitle("Ranking and Sorting - Results");
    string query = readLine("Enter your search query: ");
    SearchResponse response = engine.search(query);

    if (response.status != STATUS_OK)
    {
        cout << "\n" << response.message << endl;
        return;
    }

    cout << "\nBefore sorting (in document ID order):" << endl;
    for (int i = 0; i < (int)response.unsorted.size(); i++)
    {
        cout << "  Doc " << response.unsorted[i].docId << "  "
             << response.unsorted[i].title << "  score " << response.unsorted[i].score << "%" << endl;
    }

    cout << "\nAfter Merge Sort (highest score first):" << endl;
    for (int i = 0; i < (int)response.results.size(); i++)
    {
        cout << "  Rank " << (i + 1) << ": Doc " << response.results[i].docId << "  "
             << response.results[i].title << "  score " << response.results[i].score << "%" << endl;
    }
}

// ---------------- 7. Performance ----------------

void performanceScreen(SearchEngine& engine)
{
    vector<string> queries;
    string query = readLine("Enter a query to test (or press Enter for the default queries): ");
    if (query != "")
    {
        queries.push_back(query);
    }
    else
    {
        queries.push_back("c++ programming");
        queries.push_back("data structures");
        queries.push_back("search engine index");
        queries.push_back("python");
        queries.push_back("quantum");
    }
    runPerformanceTest(engine, queries);
}

// ---------------- 9. Autocomplete ----------------

void autocompleteScreen(SearchEngine& engine)
{
    printTitle("Autocomplete - Trie");
    string prefix = readLine("Type the start of a word (e.g. pro): ");

    while (prefix != "")
    {
        vector<Suggestion> list = engine.suggest(prefix, 8);
        if (list.size() == 0)
        {
            cout << "No keyword starts with \"" << prefix << "\"." << endl;
        }
        else
        {
            cout << "Suggestions:" << endl;
            for (int i = 0; i < (int)list.size(); i++)
                cout << "  " << (i + 1) << ". " << list[i].word
                     << "  (in " << list[i].documentCount << " documents)" << endl;
        }
        prefix = readLine("\nType another start of a word (or press Enter to go back): ");
    }
}

// ---------------- 10. Top-K ----------------

void topKScreen(SearchEngine& engine)
{
    printTitle("Top-K Results - Priority Queue (Max Heap)");
    string query = readLine("Enter your search query: ");
    SearchResponse response = engine.search(query);

    if (response.status != STATUS_OK)
    {
        cout << "\n" << response.message << endl;
        return;
    }

    int k = atoi(readLine("How many top results (k)? ").c_str());
    if (k <= 0)
    {
        cout << "Please enter a number greater than 0." << endl;
        return;
    }

    engine.keepTopK(response, k);
    cout << "\n" << response.total << " matches. Top " << response.results.size()
         << " taken from the max heap:" << endl;
    printResults(response);
}

// ---------------- 11. History ----------------

void historyScreen(SearchEngine& engine)
{
    printTitle("Search History - Stack (Last In, First Out)");
    engine.displayHistory();
}

// ---------------- 12. Undo ----------------

void undoScreen(SearchEngine& engine)
{
    printTitle("Undo Last Added Document - Stack");
    cout << "Documents on the undo stack: " << engine.undoCount() << endl;
    string message;
    engine.undoLastAdd(message);
    cout << message << endl;
}

// ---------------- 13. Find by ID ----------------

void findByIdScreen(SearchEngine& engine)
{
    printTitle("Find Document by ID - Binary Search");
    int id = atoi(readLine("Enter document ID: ").c_str());
    if (id <= 0)
    {
        cout << "Please enter a valid ID (a number greater than 0)." << endl;
        return;
    }

    DocumentManager& manager = engine.getDocuments();
    int binarySteps = 0;
    int linearSteps = 0;

    cout << "\nBinary Search on " << manager.count() << " documents sorted by ID:" << endl;
    int position = manager.binarySearchById(id, binarySteps, true);
    manager.linearSearchById(id, linearSteps);

    if (position == -1)
    {
        cout << "Document " << id << " not found." << endl;
    }
    else
    {
        cout << endl;
        manager.getDocument(position).display();
    }

    cout << "\nBinary Search: " << binarySteps << " comparison(s)   O(log n)" << endl;
    cout << "Linear Search: " << linearSteps << " comparison(s)   O(n)" << endl;
}

// ---------------- 8. Web server ----------------

void webServerInfo()
{
    printTitle("Web Server");
    cout << "The website is a separate program: server.cpp" << endl;
    cout << "On Windows, double-click run_website.bat." << endl;
    cout << "It starts the C++ server and opens http://127.0.0.1:8080 in the browser." << endl;
}

// ---------------- Main ----------------

void showMenu()
{
    printTitle("Mini Search Engine - Main Menu");
    cout << "1. Document Management (Add / View / Search)" << endl;
    cout << "2. File Handling - Load Data" << endl;
    cout << "3. Text Processing - Example" << endl;
    cout << "4. Indexing - Inverted Index" << endl;
    cout << "5. Search Module" << endl;
    cout << "6. Ranking and Sorting" << endl;
    cout << "7. Performance Comparison (Indexed vs Linear)" << endl;
    cout << "8. Web Server (how to open the HTML page)" << endl;
    cout << "9. Autocomplete (Trie)" << endl;
    cout << "10. Top-K Results (Priority Queue)" << endl;
    cout << "11. Search History (Stack)" << endl;
    cout << "12. Undo Last Added Document (Stack)" << endl;
    cout << "13. Find Document by ID (Binary Search)" << endl;
    cout << "0. Exit" << endl;
}

int main()
{
    SearchEngine engine;
    engine.setFilePath(DATA_FILE);

    // Start of the program: load the file and build the index
    int skipped = 0;
    if (engine.initialize(skipped) == false)
    {
        cout << "Error: file not found: " << DATA_FILE << endl;
        cout << "Starting with an empty collection." << endl;
    }
    else
    {
        cout << "Loaded " << engine.getDocuments().count() << " documents from " << DATA_FILE
             << ". Index has " << engine.getIndex().getKeywordCount() << " keywords." << endl;
    }

    string choice = "";
    while (choice != "0")
    {
        showMenu();
        choice = readLine("Enter your choice: ");
        if (!cin)
            break;

        if (choice == "1")
            documentMenu(engine);
        else if (choice == "2")
            fileScreen(engine);
        else if (choice == "3")
            textScreen(engine);
        else if (choice == "4")
            indexScreen(engine);
        else if (choice == "5")
            searchScreen(engine);
        else if (choice == "6")
            rankingScreen(engine);
        else if (choice == "7")
            performanceScreen(engine);
        else if (choice == "8")
            webServerInfo();
        else if (choice == "9")
            autocompleteScreen(engine);
        else if (choice == "10")
            topKScreen(engine);
        else if (choice == "11")
            historyScreen(engine);
        else if (choice == "12")
            undoScreen(engine);
        else if (choice == "13")
            findByIdScreen(engine);
        else if (choice != "0")
            cout << "Invalid choice. Please enter 0 to 13." << endl;
    }

    cout << "Goodbye!" << endl;
    return 0;
}
