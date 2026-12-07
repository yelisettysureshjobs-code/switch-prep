#include <bits/stdc++.h>
using namespace std;

int main()
{

    int n;
    cin >> n;
    vector<vector<int>> v(n, vector<int>(n, 0));
    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < n; j++)
        {
            cin >> v[i][j];
        }
    }
    int l = 0, r = n - 1;
    while (l < r)
    {
        if (v[l][r] == 1)
            l++;
        else if (v[l][r] == 0)
            r--;
    }
    int colSum = 0, rowsum = 0;
    for (int i = 0; i < n; i++)
    {
        rowsum += v[r][i];
    }
    for (int i = 0; i < n; i++)
    {
        colSum += v[i][r];
    }
    if (rowsum == 1 && colSum == n)
    {
        cout << r << endl;
    }
    else
    {
        cout << -1 << endl;
    }
}