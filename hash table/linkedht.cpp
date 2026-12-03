//线性探测哈希表的缺陷：
//1.发生哈希冲突时，靠近On的时间复杂度，存储遍慢了能否优化呢？
//2.多线程环境，线性探测所用到的基于数组实现的哈希表，只能给全局的表用互斥锁来保证哈希表的原子操作，保证线程安全
//，可以用分段的锁，既保证了线程安全，又有一定的并发量，提高了效率

//链式哈希表 vector<list<int>>table
//优化1：当链表长度大于8，把桶里面的这个链表转化成红黑树O（logn）
//优化2：链式哈希表每个桶都可以创建自己的互斥锁，不同桶中的链表操作，可以并发执行起来


#include <iostream>
#include<vector>
#include<list>
#include <algorithm>
using namespace std;
//链式哈希表
class HashTable
{
public:
    HashTable(int size=primes_[0],double loadFactor=0.75)
        :useBucketNum_(0)
        ,loadFactor_(loadFactor)
        ,primeIdx_(0)
        {
            if(size!=primes_[0])
            {
                for(;primeIdx_<PRIME_SIZE;primeIdx_++)
                {
                    if(primes_[primeIdx_]>=size)
                        break;
                }
                if(primeIdx_==PRIME_SIZE)//用户传入的数据过大，上面的for跳出来了
                {
                    primeIdx_--;//取素数表的最后一个
                }
            }
            table_.resize(primes_[primeIdx_]);
        }
    //析构不用写了，vector和list会自动释放内存，我们没有手动开辟内存
public:
        //增加元素，不能重复插入key
        void insert(int key)
        {
            //判断扩容
            double factor=useBucketNum_*1.0/table_.size();
            cout<<"factor:"<<factor<<endl;
            if(factor>loadFactor_)
            {
                expand();
            }
            int idx=key%table_.size();
            if(table_[idx].empty())
            {
                useBucketNum_++;//只有这个桶是空的，才要++
                table_[idx].emplace_front(key);//桶如果是空的，直接插入元素
            }
            else
            {
                //使用全局的::find泛型算法，而不是调用自己的成员发放find
                auto it=::find(table_[idx].begin(),table_[idx].end(),key);
                if(it==table_[idx].end())
                {
                    //则key不存在
                    table_[idx].emplace_front(key);
                }
                else
                {
                    //找到了，不会重复插了

                }
            }
        }
        //删除元素
        void erase(int key)
        {
            int idx=key%table_.size();
            auto it=::find(table_[idx].begin(),table_[idx].end(),key);
            if(it!=table_[idx].end())
            {
                table_[idx].erase(it);//链表已经提供了erase
                if(table_[idx].empty())
                {
                    useBucketNum_--;//如果是空的再--
                }
            }
        }
        //搜索元素
        bool find(int key)
        {
            int idx=key%table_.size();
            auto it=::find(table_[idx].begin(),table_[idx].end(),key);
            return it!=table_[idx].end();
        }

private:
        //扩容函数
        void expand()
        {
            if(primeIdx_+1==PRIME_SIZE)
            {
                throw "hashtable can not expand anymore!";
            }
            primeIdx_++;
            useBucketNum_=0;

            vector<list<int>>oldTable;
            //swap会不会效率很低？？不会.只是交换了两个容器的成员变量
            table_.swap(oldTable);
            table_.resize(primes_[primeIdx_]);
            for(auto list:oldTable)
            {
                for(auto key:list)
                {
                    //能进来这层循环，说明桶里是有东西的
                    //因为只有“桶里有元素”时，才会有 key 可遍历。
                     int idx=key%table_.size();
                    if(table_[idx].empty())
                    {
                        useBucketNum_++;
                    }
                        table_[idx].emplace_front(key);
                }
            }
        }
private:
    vector<list<int>> table_;//哈希表的数据结构
    int useBucketNum_;//记录桶的个数
    double loadFactor_;//记录哈希表装载因子

    static const int PRIME_SIZE=10;//素数表的大小
    static int primes_[PRIME_SIZE];//素数表
    int primeIdx_;//当前使用的素数下标
};
int HashTable::primes_[PRIME_SIZE]={3,7,23,47,97,251,443,911,1471,42773};
int main()
{
    HashTable htable;
    htable.insert(21);
    htable.insert(32);
    htable.insert(14);
    htable.insert(15);
    htable.insert(12);
    htable.insert(27);
    htable.insert(12);
    htable.insert(20);

    cout<<htable.find(15)<<endl;
    htable.erase(15);
    cout<<htable.find(15)<<endl;
    

    return 0;
}
