//给一组数据，查重或统计重复的次数
#include <iostream>
#include <unordered_map>
#include <unordered_set>
#include <stdlib.h>
#include <time.h>
#include <vector>
using namespace std;

//问题5：有两个文件分别是a和b，里面放了很多ip地址（ur地址,email地址），让你找出来两个文件重复的
//ip，输出出来
//-->hashtable
//答案：把a文件中的ip放在一个哈希表中，一次遍历b里的ip，每遍历一个ip，在哈希表中
//搜索一下，搜到的，及时两个文件重复的ip并输出(用到了哈希表的查询O1)



//问题6::有两个文件分别是a和b，各自存放了约1亿条ip地址，每个ip地址是4个字节
//限制内存使用100M，让找出来两个文件中重复的ip地址并输出
//
//1亿=100M,100M*4=400M,400M*2=800M字节(unordered_map有key和value),因
//此不能用问题5的方法

// 第一步：分桶。
// 用相同的哈希函数，将文件A和文件B中的IP地址分别分到11个桶中。
// 第二步：对应。
// 保证相同的IP地址通过一定的哈希函数进入相同编号的桶，例如相同IP都进入A3和B3。
// 第三步：比较。
// 依次取出对应的两个桶，只将其中一个桶加载到内存中建立哈希表，再读取另一个桶进行查找。
// 第四步：输出。
// 查找到的IP地址就是两个文件中的重复IP，将其输出。
// 核心：
// > 大文件 → 哈希分桶 → 相同IP进入同一桶 → 逐桶比较 → 找出重复IP。


#if 0
int main()
{
    string src="jjhfgiyurtytrs";
    //4.找出以一个没有重复出现过的字符
    unordered_map<int,int>m;
    for(char ch:src)
    {
        m[ch]++;
    }
    for(char ch:src)
    {
        if(m[ch]==1)
        {
            cout<<"第一个没有重复出现过的字符是:"<<ch<<endl;
            return 0;
        }
    }
    cout<<"所有字符都重复出现过"<<endl;
    return 0;
}
#endif
#if 0
int main()
{
   //…………………………模拟问题vector中放原始的数据…………………………
    vector<int>vec;
    srand(time(NULL));
    for(int i=0;i<10000;i++)
    {
        vec.push_back(rand()%10000);
    }

    //……………1.找第一个出现重复的数字………………
    /* unordered_set<int>s1;
    for(auto key:vec)
    {
        auto it=s1.find(key);
        if(it==s1.end())
        {
            s1.insert(key);
        }
        else
        {
            cout<<"key:"<<key<<endl;
            break;
        }
    }  */




    //  2.统计重复数以及出现的次数字
    
    /* unordered_map<int,int>m1;
    for(int key:vec)
    {
        //pair,first,second
        auto it=m1.find(key);
        if(it==m1.end())
        {
            m1.emplace(key,1);
        }
        else
        {
            it->second+=1;
        }

       //这个for循环里只写一个m1[key]++也行;本质上是在做“按 key 统计出现次数”。
// 如果这个 key 还没在 m1 里出现过，m1[key] 会先被自动插入，
// 默认值是 0
// 然后 ++ 会把它变成 1
// 第二次遇到同样的数直接把已有的 1 变成 2 

    }
    for(auto pair:m1)
    {
        if(pair.second>1)
        {
            cout<<"key:"<<pair.first<<"cnt:"<<pair.second<<endl;
        }
    } */


//3.一组数据有些数字是重复的，把重复的数字过滤掉，每个数字只出现一次
    /* unordered_set<int>s1;
    for(auto key:vec)
    {
        s1.emplace(key);
    }//直接过滤掉了，因为unordered_set不能存重复数字 */




}
#endif