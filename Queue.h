// Queue.h
// QUEUE (FIFO: First In, First Out) built with a LINKED LIST.
// Used for indexing: every document ID joins the back of the queue,
// and the indexer takes IDs from the front, one by one.
//
//   front -> [1] -> [2] -> [3] <- rear
//   dequeue() gives 1, then 2, then 3.

#ifndef QUEUE_H
#define QUEUE_H

#include <iostream>
using namespace std;

class QueueNode
{
public:
    int data;
    QueueNode* next;

    QueueNode(int value)
    {
        data = value;
        next = NULL;
    }
};

class Queue
{
private:
    QueueNode* front;
    QueueNode* rear;
    int count;

public:
    Queue()
    {
        front = NULL;
        rear = NULL;
        count = 0;
    }

    ~Queue()
    {
        while (isEmpty() == false)
            dequeue();
    }

    bool isEmpty()
    {
        return front == NULL;
    }

    int size()
    {
        return count;
    }

    // Add at the rear
    void enqueue(int value)
    {
        QueueNode* newNode = new QueueNode(value);
        if (rear == NULL)
        {
            front = newNode;          // queue was empty
            rear = newNode;
        }
        else
        {
            rear->next = newNode;
            rear = newNode;
        }
        count++;
    }

    // Remove from the front. Returns -1 if the queue is empty.
    int dequeue()
    {
        if (isEmpty())
        {
            cout << "Queue is empty!" << endl;
            return -1;
        }

        QueueNode* temp = front;
        int value = temp->data;
        front = front->next;
        if (front == NULL)
            rear = NULL;              // queue became empty
        delete temp;
        count--;
        return value;
    }

    void display()
    {
        cout << "Queue (front -> rear): ";
        QueueNode* current = front;
        while (current != NULL)
        {
            cout << current->data << " ";
            current = current->next;
        }
        cout << endl;
    }
};

#endif
