#include <iostream>
using namespace std;

//桶的状态
enum State
{
    STATE_UNUSE,//从未使用过的桶
    STATE_USING,//正在使用的桶
    STATE_DEL,//元素被删除了的桶
};

//桶的类型
struct Bucket
{
    Bucket(int key=0,State state=STATE_UNUSE)
        :key_(key)
        ,state_(state)
    {}
    int key_;
    State state_;

};

//线性探测哈希表类型
class HashTable
{
public:
    HashTable(int size=primes_[0],double loadFactor=0.75)
        :useBucketNum_(0)
        ,loadFactor_(loadFactor)
        ,primeIdx_(0)
    {
        //把用户传入的size调整到最近的比较大的素数上
        if(size!=primes_[0])
        {
            for(;primeIdx_<PRIME_SIZE;primeIdx_++)
            {
                if(primes_[primeIdx_]>size)//大于等于是不是更好一点，不然用户选7，代码却用了23
                    break;
            }
            //用户传入的size值过大，已经超过最后一个素数，调整到最后一个素数
            if(primeIdx_==PRIME_SIZE)
            {
                primeIdx_--;
            }
        }
        tableSize_=primes_[primeIdx_];
        table_=new Bucket[tableSize_];
    }
    ~HashTable()
    {
        delete[]table_;
        table_=nullptr;
    }

public:
    //插入元素
    //散列函数用的除留余数法，也可以用其他的方法如f=a*key+b(a,b为常数)
    bool insert(int key)
    {
        //考虑扩容
        double factor=useBucketNum_*1.0/tableSize_;//变成浮点数，不然结果一直为0
        cout<<"factor:"<<factor<<endl;
        if(factor>loadFactor_)
        {
            //哈希表开始扩容
            expand();
        }
        int idx=key%tableSize_;//应该放在idx位
        #if 0
        if(table_[idx].state_!=STATE_USING)//典型的do一次后开始循环，可以优化为dowhile的
        {
            table_[idx].state_=STATE_USING;
            table_[idx].key_=key;
            return true; 
        }
        for(int i=(idx+1)%tableSize_;i!=idx;i=(i+1)%tableSize_)
        {
            if(table_[i].state_!=STATE_USING)
            {
            table_[i].state_=STATE_USING;
            table_[i].key_=key;
            return true; 
            }
        }
        #endif
        int i=idx;
        do//散列冲突处理，这里用的线性探测法，也可以用链地址法，二次探测等
        {
            if(table_[i].state_!=STATE_USING)
            {
            table_[i].state_=STATE_USING;
            table_[i].key_=key;
            useBucketNum_++;
            return true; 
            }
            i=(i+1)%tableSize_;
        }while(i!=idx);
        return false;//一般不会到这一步
    }

    //删除元素
    bool erase(int key)
    {
        int idx=key%tableSize_;
        int i=idx;
        do
        {
            if(table_[i].state_==STATE_USING&&table_[i].key_==key)
            {
                table_[i].state_=STATE_DEL;//逻辑删除就可以
                useBucketNum_--;
                //先不return，要删除所有的
            }
            i=(i+1)%tableSize_;
        } while (table_[i].state_!=STATE_UNUSE&&i!=idx);//遇见空的格子的话就说明不存在这个元素，可以跳出了

        return true;//不用returnfalse 了，如果key不存在，相当于什么也没删，操作也是成功的
    }
    
    //查询元素
    bool find(int key)
    {
        int idx=key%tableSize_;

        int i=idx;
        do
        {
            if(table_[i].state_==STATE_USING&&table_[i].key_==key)
            {
                return true;
            }
            i=(i+1)%tableSize_;
        } while (table_[i].state_!=STATE_UNUSE&&i!=idx);
        return false;
    }
private:
    void expand()
    {   
        ++primeIdx_;
        if(primeIdx_==PRIME_SIZE)
        {
            //说明他已经指向素数表的最后一个了
            throw "HashTable is too large,can not expand anymore!";
        }

        Bucket *newTable=new Bucket[primes_[primeIdx_]];
        for(int i=0;i<tableSize_;i++)
        {
            if(table_[i].state_==STATE_USING)//旧表有效的数据，重新哈希放到扩容后的新表
            {
                int idx=table_[i].key_%primes_[primeIdx_];

                int k=idx;
                do
                {
                    if(newTable[k].state_!=STATE_USING)
                    {
                        newTable[k].state_=STATE_USING;
                        newTable[k].key_=table_[i].key_;
                        break;//break之后跳出while，进入for的下一个数字开始插入
                        //不用再操作useBucketNum_了
                    }
                } while (k!=idx);
                
            }
        }
        delete[]table_;
        table_=newTable;
        tableSize_=primes_[primeIdx_];
    }
private:
    Bucket* table_;//指向动态开辟的哈希表
    int tableSize_;//哈希表当前的长度
    int useBucketNum_;//已经使用的桶的个数
    double loadFactor_;//哈希表的装载因子如0.75

    static const int PRIME_SIZE=10;//素数表的大小
    static int primes_[PRIME_SIZE];//素数表
    int primeIdx_;//当前使用的素数下标
    //primes_ 不是某个单独 HashTable 对象自己的数据，
    //而是“整个类共享的一张常量表”
    //也就是说这个数组属于类本身，而不是属于某个具体实例。
    //如果去掉，会导致每个对象都占用一份数组内存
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
    
}


