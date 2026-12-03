#include <iostream>
//见附件1
#include<vector>
#include <stdlib.h>
#include <time.h>
#include<queue>//包含队列和优先级队列，优先级队列默认是大根堆
#include <unordered_map>
#include <functional>
using namespace std;

//求重复次数,把查重和topk综合起来
int main()
{
    vector<int>vec;
    srand(time(NULL));
    for(int i=0;i<10000;i++)
    {
        vec.push_back(rand()%1000);
    }
    //统计重复次数最少得前三个数字
    unordered_map<int,int> map;
    int k=3;
    for(auto key:vec)
    {
        map[key]++;
    }
    //放入大根堆的时候需要放key-value键值对
    using Type=pair<int,int>;
    using Comp=function<bool(const Type&,const Type&)>;
    priority_queue<Type,vector<Type>,Comp> maxheap(
        [](const Type&a,const Type&b)->bool{
            return a.second<b.second;
        }
    );
    auto it=map.begin();
    for(int i=0;i<k;i++,++it)
    {
        maxheap.push(*it);
    }

    for(;it!=map.end();++it)
    {
        if(maxheap.top().second>it->second)
        {
            maxheap.pop();
            maxheap.push(*it);
        }
    }
    while(!maxheap.empty())
    {
        cout<<"key:"<<maxheap.top().first
        <<"cnt:"<<maxheap.top().second<<endl;
        maxheap.pop();
    }
}






#if 0//求最小的前五个元素
int main()
{
    vector<int>vec;
    srand(time(NULL));
    for(int i=0;i<1000;i++)
    {
        vec.push_back(rand()%10000);
    }

    //求vec中值最小的前五个元素
    priority_queue<int>maxheap;
    int k=5;
    //由前k个元素构建一个大根堆
    for(int i=0;i<k;i++)
    {
        maxheap.push(vec[i]);
    }

    //遍历剩余的元素直到最后
    for(int i=5;i<vec.size();i++)
    {
        if(maxheap.top()>vec[i])
        {
           maxheap.pop();
           maxheap.push(vec[i]); 
        }
    }
    //输出结果
    while(!maxheap.empty())
    {
        cout<<maxheap.top()<<" ";
        maxheap.pop();
    }
    cout<<endl;
}
#endif