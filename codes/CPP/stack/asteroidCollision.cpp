#include <bits/stdc++.h>
using namespace std;

int main()
{
    int n;
    cin >> n;
    stack<int> st;
    vector<int> v(n, 0);
    for (int i = 0; i < n; i++)
    {
        cin >> v[i];
    }

    for (int i : v)
    {
        if (i > 0)
        {
            st.push(i);
        }
        else
        {
            while (!st.empty() && st.top() < -1 * i)
            {
                st.pop();
            }
            if (!st.empty() && st.top() == -1 * i)
            {
                st.pop();
            }
            else if (st.empty() || st.top() < 0)
            {
                st.push(i);
            }
        }
    }
    cout << st.size() << endl;
    while (!st.empty())
    {
        cout << st.top() << endl;
        st.pop();
    }
}