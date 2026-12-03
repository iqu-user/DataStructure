#include <iostream>
#include <functional>
#include <stdlib.h>
#include <time.h>
using namespace std;
//优先级队列实现
class PriorityQueue
{
public:
    using Comp=function<bool(int ,int )>;
    PriorityQueue(int cap=20,Comp comp=greater<int>())
        :size_(0)
        ,cap_(cap)
        ,comp_(comp)
    {
        que_=new int[cap_];
    }
    PriorityQueue(Comp comp)
        :size_(0)
        ,cap_(20)
        ,comp_(comp)
    {
        que_=new int[cap_];
    }

    ~PriorityQueue()
    {
        delete[]que_;
        que_=nullptr;
    }

public:
    //入堆
    void push(int val)
    {   
        //判断扩容
        if(size_==cap_)
        {
            int *p=new int[2*cap_];
            //操作的是整形可以直接memcpy
            memcpy(p,que_,cap_*sizeof(int));
            delete[]que_;
            que_=p;
            cap_*=2;
        }
        if(size_==0)
        {
            que_[size_]=val;//只有一个元素，不用进行上浮调整

        }
        else
        {
            //堆里有多个元素，需要进行上浮调整
            siftUp(size_,val);
        }
        size_++;
    }
    //出堆
    void pop()
    {
        if(size_==0)
            throw "container is empty!";

        size_--;//第一次减后变成末尾元素
        if(size_>0)
        {
            //删除堆顶元素，还有剩余的元素，要进行上浮调整
            siftDown(0,que_[size_]);
        }
    }
    bool empty()const{return size_==0;}

    int top()const
    {
        if(size_==0)
            throw "container is empty!";
        return que_[0];
    }
    int size()const{return size_;}
    //出堆下沉调整O(logn)
    void siftDown(int i,int val)
    {
        //while(i<=(size_-2)/2)//小于等于最后一个有孩子的节点,size-1是末尾元素,再减1除以2是父亲
        //老师简化后写成了i<size/2
        while(2*i+1<size_)//替换上一行,避免size==1时发生错误
        {
            int child=2*i+1;//第i个节点的左孩子
            if(child+1<size_&& comp_(que_[child+1],que_[child]))//右孩子超过size了就没有右孩子了
            {
                //如果i节点右孩子的值大于做孩子，child记录有孩子的下标-->方便之后让左右较大的那个上浮
                child=child+1;
            }

            if(comp_(que_[child],val))
            {
                que_[i]=que_[child];
                i=child;
            }
            //如果已经满足堆的性质就提前结束
            else{
                break;
            }
        }

        que_[i]=val;
    }
    
private:
    //入堆上浮调整
    void siftUp(int i,int val)
    {
        while(i>0)//最多计算到根节点
        {
            int father=(i-1)/2;
            if(comp_(val,que_[father]))//greater比较大于
            {
                que_[i]=que_[father];
                i=father;
            }
            else
            {
                break;
            }
        }
        que_[i]=val;
    }
private:
    int *que_;//指向动态扩容的数组
    int size_;//数组元素的个数
    int cap_;//数组的总空间大小
    Comp comp_;

};

int main()
{
    srand(time(0));
    PriorityQueue que;//基于大根堆实现的优先级队列
    //PriorityQueue que([](int a,int b){return a<b;});//基于小根堆
    for(int i=0;i<10;i++)
    {
        que.push(rand()%100);
    }
    while(!que.empty())
    {
        cout<<que.top()<<" ";
        que.pop();
    }
        cout<<endl;
}