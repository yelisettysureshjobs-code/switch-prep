#include <bits/stdc++.h>
using namespace std;

class Node
{
public:
    int key, value;
    Node *next, *prev;
    Node(int key, int val)
    {
        this->key = key;
        this->value = val;
        this->next = nullptr;
        this->prev = nullptr;
    }
};
class LRUCache
{
public:
    int cap;
    Node *head, *tail;
    map<int, Node *> m;
    LRUCache(int capacity)
    {
        cap = capacity;
        head = new Node(-1, -1);
        tail = new Node(-1, -1);
        head->next = tail;
        tail->prev = head;
    }

    int get(int key)
    {
        if (m.find(key) == m.end())
            return -1;
        Node *foundNode = m[key];
        foundNode->prev->next = foundNode->next;
        foundNode->next->prev = foundNode->prev;
        foundNode->next = head->next;
        foundNode->prev = head;
        head->next->prev = foundNode;
        head->next = foundNode;
        return foundNode->value;
    }

    void put(int key, int value)
    {
        if (m.find(key) != m.end())
        {
            Node *foundNode = m[key];
            foundNode->value = value;
            foundNode->prev->next = foundNode->next;
            foundNode->next->prev = foundNode->prev;
            foundNode->next = head->next;
            foundNode->prev = head;
            head->next->prev = foundNode;
            head->next = foundNode;
        }
        else
        {
            if (cap > 0)
            {
                cap--;
                Node *newNode = new Node(key, value);
                newNode->next = head->next;
                newNode->prev = head;
                head->next->prev = newNode;
                head->next = newNode;
                m[key] = newNode;
            }
            else
            {
                Node *removeNode = tail->prev;
                removeNode->prev->next = tail;
                tail->prev = removeNode->prev;
                m.erase(removeNode->key);
                delete removeNode;
                Node *newNode = new Node(key, value);
                newNode->next = head->next;
                newNode->prev = head;
                head->next->prev = newNode;
                head->next = newNode;
                m[key] = newNode;
            }
        }
    }
};
