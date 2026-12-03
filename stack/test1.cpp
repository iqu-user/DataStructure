#include <bits/stdc++.h>
using namespace std;
int main()
{
    int q;
    cin>>q;
    stack<int>sta;
    vector<int>v;
    for(int i=0;i<q;i++)
    {
        int n;
        int flag=0;
        cin>>n;
        for(int j=0;j<n;j++)
        {
            int num;
            cin>>num;
            v.push_back(num);
        }
        int l=0;
        for(int k=0;k<n;k++)
        {
            int nu;
            cin>>nu;
            if(sta.empty()){while(v[l]!=nu){sta.push(v[l]);l++;}}
            else{if(sta.top()!=nu){
                l++;
                sta.push(v[l]);
                if(sta.top()!=nu){flag=1;break;}
            }}
            //现在v[l]就是出栈的第一个数
            sta.pop();
            
        }
        if(flag==0)cout<<"Yes"<<endl;
        else if(flag==1)cout<<"No"<<endl;      
    }
}