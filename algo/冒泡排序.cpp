//On^2 稳定的
#include <iostream>
#include <stdlib.h>
#include <time.h>

using namespace std;
//冒泡排序是所有排序算法效率最低的，原因是数据交换的次数太多
//稳定性：在原始的数据序列中，相同元素经过排序后他们的前后顺序没有改变，就叫稳定的，否则的叫做不稳定的排序
void BubbleSort(int arr[],int size)
{   
    bool flag=false;
    for(int i=0;i<size-1;i++)//size改为size-1，最后一趟就不用循环了,算是优化
    {
        for(int j=0;j<size-1-i;j++)//j最多取到倒数第二个
        {
            if(arr[j]>arr[j+1])
            {
                int tmp=arr[j];
                arr[j]=arr[j+1];
                arr[j+1]=tmp;
                flag=true;
            }
        }
        if(!flag)
        {
            //没有做任何的数据交换，数据已经有序
            return;
        }
    }
}

int main()
{
    srand(time(0));
    int arr[10];
    for(int i=0;i<10;i++)
    {arr[i]=rand()%100;
    }
    BubbleSort(arr,10);
    for(int i=0;i<10;i++)
    {
        cout<<arr[i]<<" ";
    }
    cout<<endl;
}
