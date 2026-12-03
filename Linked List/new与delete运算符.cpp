//malloc和free称作库函数
//new和delete称作运算符
//new不仅可以做内存开辟，还可以做内存初始化操作
// malloc开辟内存失败，是通过返回值和nullptr作比较
// new开辟内存失败，是通过抛出bad_alloc类型的异常来判断


#include <iostream>
using namespace std;
int main()
{
    int *p1=new int(20);
    int *p2=new (nothrow)int;//申请一块int大小的内存，申请失败时不要抛出异常
    const int *p3=new const int(40);
    //定位new
    int data=0;
    int *p4=new(&data) int(50);//data现在变成50了
}

#if 0
int main()
{
    int *p=(int*)malloc(sizeof(int));
    if(p==nullptr)
    {
        return -1;
    }
    *p=20;
    free(p);
    

    int *p1=new int(20);
    delete p1;

    int *q=(int*)malloc(sizeof(int)*20);
    if(p==nullptr)
    {
        return -1;
    }
    free(q);

    // int *q1=new int[20];//20个int
    int *q1=new int[20]();//20个int，初始化为0
    delete[]q1;

    return 0;
}
#endif