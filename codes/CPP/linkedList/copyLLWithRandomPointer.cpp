#include <bits/stdc++.h>
using namespace std;

class Node
{
public:
    int val;
    Node *next;
    Node *random;
    Node(int val)
    {
        this->val = val;
        this->next = nullptr;
        this->random = nullptr;
    }
    Node()
    {
        this->val = -1;
        this->next = nullptr;
        this->random = nullptr;
    }
};

Node *copyRandom(Node *cur)
{
    // add new nodes between the cur nodes
    Node *temp = cur;
    while (temp != nullptr)
    {
        Node *newNode = new Node(temp->val);
        newNode->next = temp->next;
        temp->next = newNode;
        temp = temp->next->next;
    }
    // connect the random node for the newly added nodes
    temp = cur;
    while (temp != nullptr)
    {
        if (temp->random == nullptr)
            continue;
        temp->next->random = temp->random->next;
        temp = temp->next->next;
    }
    // break the new nodes and join them with each other;
    temp = cur;
    Node *ans = cur->next;
    Node *tempAns = ans;
    while (temp != nullptr)
    {
        temp->next = temp->next->next;
        if (tempAns->next != nullptr)
            tempAns->next = tempAns->next->next;
        temp = temp->next;
        tempAns = tempAns->next;
    }
    return ans;
}

int main()
{
}