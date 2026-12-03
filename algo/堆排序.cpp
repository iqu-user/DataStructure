//On*logn  不稳定

#include <iostream>
#include <time.h>
#include <stdlib.h>
using namespace std;

//堆的下沉调整
void siftDown(int arr[],int i,int size)
{
    int val=arr[i];
    while(i<size/2)//小于等于最后一个有孩子的节点,size-1是末尾元素,再减1除以2是父亲
        //老师简化后写成了i<size/2
    {
        int child=2*i+1;
        if(child+1<size&&arr[child+1]>arr[child])//存在右孩子并且右孩子大于左孩子
        {
            child=child+1;
        }

        if(arr[child]>val)
        {
            arr[i]=arr[child];
            i=child;//i继续指向他的孩子。一直调整到最后一个有孩子的节点
        }
        else 
        {
            break;
        }

    }
    arr[i]=val;
}
void HeapSort(int arr[],int size)
{
    //末尾元素下标
    int n=size-1;

    //从末尾往前数第一个非叶子结点开始,向上依此下沉
    for(int i=(n-1)/2;i>=0;i--)
    {
        siftDown(arr,i,size);
    }

    //把堆顶元素和末尾元素进行交换，从堆顶开始进行下沉操作
    for(int i=n;i>0;i--)
    {
        int tmp=arr[0];
        arr[0]=arr[i];
        arr[i]=tmp;
        //交换完后，再进行下沉调整的时候就不考虑刚交换的末尾元素了
        siftDown(arr,0,i);//第三个参数，参与调整的元素个数
    }
}
int main()
{
    int arr[10];
    srand(time(0));
    for(int i=0;i<10;i++)
    {
        arr[i]=rand()%100+1;
    }
    for(int v:arr)
    {
        cout<<v<<" ";
    }
    cout<<endl;

    HeapSort(arr,10);
    for(int v:arr)
    {
        cout<<v<<" ";

    }
    cout<<endl;
}
// 堆排序先将数组构造成一个大根堆，使堆顶元素成为当前最大值。
// 然后交换堆顶和数组末尾元素，将最大值放到最终位置，
// 再对剩余元素进行下沉调整，
// 重新维护大根堆。不断重复这一过程，最终得到升序数组。