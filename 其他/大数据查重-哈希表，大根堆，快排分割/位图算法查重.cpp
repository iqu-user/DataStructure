//详见附件1
//缺点：数据没有多少，但是最大值却很大，比如有10个整数，最大值是10亿
//那么就得按10亿这个数字计算开辟位图数组的大小，浪费内存空间
//无法区分出一个数出现了几次

//推荐场景:数据的个数和序列里数字的最大值相当,或者>=
#include <iostream>
#include <unordered_map>
#include <unordered_set>
#include <stdlib.h>
#include <time.h>
#include <vector>
#include <memory>//智能指针
using namespace std;


/* 问题：
有1亿个整数，最大值不超过1亿，问有哪些元素重复了
谁是第一个重复的？(2个位保存数据的状态-->index和offset需要再操作一下)
谁是第一个不重复的？
内存限制:100M
1亿=100M
100M*4=400M用哈希表要800M

位图算法
*/

int main()
{
    vector<int>vec{12,78,90,123,8,9};

    //定义位图数组
    //先找数里的最大值
    int max=vec[0];
    for(int i=1;i<vec.size();i++)
    {
        if(vec[i]>max)
            max=vec[i];
    }

    //max现在是一个变量，没有办法定义到栈上了，因此定义到堆上
    //int bitmap[max]中如果max过大，会撑破栈
    int *bitmap=new int[max/32+1]();//整形类型(bitmap的类型)一个元素是4个字节，32个位;加上括号使初始化为0
    unique_ptr<int[]>ptr(bitmap);
    

    //1.找第一个重复出现的数字
    for(auto key:vec)
    {
        int index=key/32;
        int offset=key%32;

        //取key对应的位的值
        if(0==(bitmap[index])&(1<<offset))
        {
            //表示key没有出现过
            //把当前为置成1
            bitmap[index]|=(1<<offset);
        }
        else{
            cout<<key<<"是第一个重复出现的数字"<<endl;
            return 0;
            //cout<<key<<"重复出现过"<<endl;不加return
        }
    }

}



