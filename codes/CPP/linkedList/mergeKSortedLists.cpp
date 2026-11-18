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
Node *mergeKLists(vector<Node *> &lists)
{
    priority_queue<pair<int, Node *>, vector<pair<int, Node *>>, greater<pair<int, Node *>>> pq;
    for(auto it:lists){
        if(it){
            pq.push({it->val,it});
        }
    }
    Node* dummy =new Node(-1),*temp;
    temp=dummy;
    while(!pq.empty()){
        auto it=pq.top();
        pq.pop();
        if(it.second!=nullptr){
            pq.push({it.second->next->val,it.second->next});
        }
        temp->next=it.second;
        temp=temp->next;
    }
    return dummy->next;
}
int main()
{

    int n;
    cin >> n;
}