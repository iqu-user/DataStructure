//下标访问、随机访问  O（1）  
//查找、搜索  O(n)
#include <iostream>
#include <stdlib.h>
#include <time.h>
#include <string.h>
using namespace std;

//整形数组，把偶数调整到数组的左边，奇数调整到数组的右边
void AdjustArray(int arr[],int size)
{
    int *p=arr;
    int *q=arr+size-1;

    while(p<q)
    {   //p->奇数
        while(p<q)
        {
            if((*p&0x1)==1)//只保留数字最低位（二进制以后一位），其余全部清零，如果等于1那么就是奇数
            {
                break;
            }
            p++;
        }
        while(p<q)
        {
            if((*q&0x1)==0)
            {
                break;
            }
            q--;
        }
        if(p<q)//这一行是因为，如果所有数都是奇数，那么上文while循环break不出来，只能靠p<q出来，于是
        //这个时候也没有必要再交换了
        {
        int tmp=*p;
        *p=*q;
        *q=tmp;
        p++;
        q--;
        }
    }
}
int main()
{
    int arr[10]={0};
    srand(time(0));
    for(int i=0;i<10;i++)
    {
        arr[i]=rand()%100;
    }

    for(int v:arr)
    {
        cout<<v<<" ";
    }
    cout<<endl;

    AdjustArray(arr,10);
    for(int v:arr)// C++ 11 引入的“范围 for 循环”。每次循环把数组里的一个元素复制出来，放到变量 v 中
    {
        cout<<v<<" ";
    }
    cout<<endl;
}

#if 0
//逆序字符串
void Reverse(char arr[],int size)
{
    char *p=arr;
    char *q=arr+size-1;
    while(p<q)
    {
        char ch=*p;
        *p=*q;
        *q=ch;
        p++;
        q--;
    }
}
int main()
{
    char arr[]="hello world";
    Reverse(arr,strlen(arr));
    cout<<arr<<endl;

}
#endif
#if 0
//数组实现
class Array
{   
public:
    Array(int size=10):mCur(0),mCap(size)
    {
        mpArr=new int[mCap]();
    }
    ~Array()
    {   if(mpArr!=nullptr)
        delete []mpArr;
        mpArr=NULL;
    }
public:
    //末尾增加元素
    void push_back(int val)
    {
        if(mCur==mCap)
        {
            expand(2*mCap);//扩容
        }
        mpArr[mCur++]=val;
    }
    //末尾删除元素
    void pop_back()
    {
        if(mCur==0)
        {
            return;
        }
        mCur--;
    }
    //按位置增加元素
    void insert(int pos,int val)//与vector不同，vector的第一个参数是iterator,相当于指针
    {
        if(pos<0||pos>mCur)//=mCur也是可以插的
        {
            return;//throw "pos invalid!";
        }
        if(mCur==mCap)
        {
            expand(2*mCap);//扩容
        }

        //移动元素
        for(int i=mCur-1;i>=pos;i--)
        {
            mpArr[i+1]=mpArr[i];
        }
        mpArr[pos]=val;
        mCur++;
    }
    //按元素删除
    void erase(int pos)//按pos删除可以跟find函数搭配
    {
        if(pos<0||pos>=mCur)
        {
            return;
        }
        for(int i=pos+1;i<mCur;i++)
        {
            mpArr[i-1]=mpArr[i];
        }
        mCur--;
    }
    //元素查询
    int find(int val)
    {
        for(int i=0;i<mCur;i++)
        {
            if(mpArr[i]==val)
            {
                return i;
            }
        }
        return -1;
    }
    //打印数据
void show()const
    {
        for(int i=0;i<mCur;i++)
        {
            cout<<mpArr[i]<<" ";
        }
        cout<<endl;
    }
private:
    void expand(int size)
    {//内部数组扩容接口
        int *p=new int[size];
        memcpy(p,mpArr,sizeof(int)*mCap);//(目标内存地址，源内存地址，要复制的字节数量)
        delete[]mpArr;

        mpArr=p;
        mCap=size;
    }
private:
    int *mpArr;//指向可扩容的数组内存
    int mCap;//数组的容量
    int mCur;//数组有效元素个数,从1开始说的。可看做最后一个位置的后继元素的下标
};

int main()
{
    Array arr;

    srand(time(0));
    for(int i=0;i<10;i++)
    {
        arr.push_back(rand()%100);
    }
    arr.show();
    arr.pop_back();
    arr.show();
    arr.insert(0,100);
    arr.show();
    int pos=arr.find(100);
    if(pos!=-1)
    {
        arr.erase(pos);
        arr.show();
    }
}
#endif