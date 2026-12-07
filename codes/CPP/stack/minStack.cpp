#include <bits/stdc++.h>
using namespace std;

class MinStack
{
    stack<int> st;
    int minElement;

public:
    MinStack()
    {
        minElement = INT_MAX;
    }

    void push(int val)
    {
        if (st.empty())
        {
            st.push(val);
            minElement = val;
        }
        else
        {

            if (minElement < val)
            {
                st.push(val);
            }
            else
            {
                st.push(2 * minElement - val);
                minElement = val;
            }
        }
    }
    void pop()
    {
        int top = st.top();
        st.pop();
        if (top < minElement)
        {
            minElement = 2 * minElement - top;
        }
    }
    int top()
    {
        if (st.top() < minElement)
        {
            return minElement;
        }
        else
        {
            return st.top();
        }
    }
    int minEle()
    {
        return minElement;
    }
};
int main()
{
    MinStack *st = new MinStack();

    st->push(2);
    st->push(1);
    cout << st->minEle() << endl;
    st->push(0);
    cout << st->minEle() << endl;
    st->pop();
    cout << st->minEle() << endl;
    st->push(4);
    st->push(3);
    st->push(5);
    cout << st->minEle() << endl;
}