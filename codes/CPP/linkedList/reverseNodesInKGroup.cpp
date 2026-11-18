#include <bits/stdc++.h>
using namespace std;
class Node
{
public:
    int val;
    Node *next;
    Node(int val)
    {
        this->val = val;
        this->next = nullptr;
    }
    Node()
    {
        this->val = -1;
        this->next = nullptr;
    }
};
void print(Node *cur)
{
    while (cur != nullptr)
    {
        cout << cur->val << " ";
        cur = cur->next;
    }
    cout << endl;
}
Node *findK(Node *cur, int k)
{

    for (int i = 1; i < k; i++)
    {
        cur = cur->next;
    }

    return cur;
}
Node *reverse(Node *cur)
{
    Node *prev = nullptr, *next = nullptr;
    while (cur != nullptr)
    {
        next = cur->next;
        cur->next = prev;
        prev = cur;
        cur = next;
    }
    return prev;
}
int main()
{
    int n, k;
    cin >> n >> k;
    Node *head = new Node(-1), *temp;
    temp = head;
    for (int i = 0; i < n; i++)
    {
        int val;
        cin >> val;
        temp->next = new Node(val);
        temp = temp->next;
    }
    head = head->next;
    temp = head;
    Node *newHead = nullptr, *prev = nullptr, *next = nullptr;
    while (temp != nullptr)
    {
        Node *kthNode = findK(temp, k);
        if (kthNode != nullptr)
        {
            next = kthNode->next;
            kthNode->next = nullptr;
            if (prev != nullptr)
            {
                prev->next = nullptr;
            }
            reverse(temp);
            if (newHead == nullptr)
            {
                newHead = kthNode;
            }
            if (prev != nullptr)
            {
                prev->next = kthNode;
            }
            temp->next = next;
            prev = temp;
            temp = next;
        }
        else
        {
            break;
        }
    }
    temp = newHead ? newHead : head;
    print(temp);
}