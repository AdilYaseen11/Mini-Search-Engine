// Stack.h
// Two STACKS (LIFO: Last In, First Out).
//
// 1. HistoryStack : ARRAY based, stores the search history (strings).
//                   The newest search is on top.
// 2. UndoStack    : LINKED LIST based, stores IDs of documents added in
//                   this session. pop() gives the last added document.

#ifndef STACK_H
#define STACK_H

#include <iostream>
#include <string>
using namespace std;

const int HISTORY_SIZE = 20;

// =============== 1. Array based stack ===============
class HistoryStack
{
private:
    string items[HISTORY_SIZE];
    int top;                    // -1 means empty

public:
    HistoryStack()
    {
        top = -1;
    }

    bool isEmpty()
    {
        return top == -1;
    }

    bool isFull()
    {
        return top == HISTORY_SIZE - 1;
    }

    int size()
    {
        return top + 1;
    }

    // If the stack is full, the oldest search (items[0]) is removed first
    void push(string query)
    {
        if (isFull())
        {
            for (int i = 0; i < top; i++)
                items[i] = items[i + 1];
            top--;
        }
        top++;
        items[top] = query;
    }

    string pop()
    {
        if (isEmpty())
        {
            cout << "Stack is empty!" << endl;
            return "";
        }
        string value = items[top];
        top--;
        return value;
    }

    string peek()
    {
        if (isEmpty())
            return "";
        return items[top];
    }

    // Item at a distance from the top: getFromTop(0) is the newest search
    string getFromTop(int distance)
    {
        return items[top - distance];
    }

    void display()
    {
        if (isEmpty())
        {
            cout << "No searches yet." << endl;
            return;
        }
        for (int i = top; i >= 0; i--)
        {
            if (i == top)
                cout << "  top -> [ " << items[i] << " ]" << endl;
            else
                cout << "         [ " << items[i] << " ]" << endl;
        }
    }
};

// =============== 2. Linked list based stack ===============
class StackNode
{
public:
    int data;
    StackNode* next;

    StackNode(int value)
    {
        data = value;
        next = NULL;
    }
};

class UndoStack
{
private:
    StackNode* top;
    int count;

public:
    UndoStack()
    {
        top = NULL;
        count = 0;
    }

    ~UndoStack()
    {
        while (isEmpty() == false)
            pop();
    }

    bool isEmpty()
    {
        return top == NULL;
    }

    int size()
    {
        return count;
    }

    // New node goes on top (at the head of the list)
    void push(int value)
    {
        StackNode* newNode = new StackNode(value);
        newNode->next = top;
        top = newNode;
        count++;
    }

    // Remove the top node. Returns -1 if empty.
    int pop()
    {
        if (isEmpty())
            return -1;

        StackNode* temp = top;
        int value = temp->data;
        top = top->next;
        delete temp;
        count--;
        return value;
    }
};

#endif
