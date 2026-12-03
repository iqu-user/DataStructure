//稳定，平均On*logn......空间复杂度是Ologn,递归的深度所占用的栈内存，函数的运行需要在栈上开辟空间
//基准数越远离中间，时间复杂度越高，最高时n*n=On^2

#include <iostream>
#include <stdlib.h>
#include <time.h>
using namespace std;
//快排分割处理函数
int Partation(int arr[],int begin,int end)
{
//2.采用三数取中法找合适的基准数
    //比较arr[l],arr[r],arr[(l+r)/2],取中间的那个与arr[l]进行交换
    int l=begin;
    int r=end;
    int val=arr[l];
    while(l<r)//5 1 3 9 8 2 6 4 7
    {
        while(l<r&&arr[r]>val)
        {
            r--;
        }
        if(l<r)
        {
            arr[l]=arr[r];//4 1 3 9 8 2 6 4 7
            l++;
        }
        while(l<r&&arr[l]<val)
        {
            l++;
        }
        if(l<r)
        {
            arr[r]=arr[l];//4 1 3 9 8 2 6 9 7
            r--;
        }//4 1 3 2 8 2 6 4 7
        //4 1 3 2 8 2(end l) 6 4 7
    }
    //l==r的位置就是基准数要放的位置
    arr[l]=val;
    return l;
}


//快排的递归接口
void QuickSort(int arr[],int begin,int end)
{
    if(begin>=end)
    {
        return;
    }
//优化1:数据小于50时使用插入排序:随着快排算法执行，数据越来越趋于有序
    // if(end-begin<=50)
    // {
    //     InsertSort(arr,begin,end);
    //     return;
    // }
    //在【begin，end】区间的元素做一次快排分割处理

    int pos =Partation(arr,begin,end);//pos是基准数
    //对基准数的左边和右边的序列分别进行快排
    QuickSort(arr,begin,pos-1);
    QuickSort(arr,pos+1,end);
}
void QuickSort(int arr[],int size)
{   
    return QuickSort(arr,0,size - 1);
}

int main()
{
    srand(time(0));
    int arr[10];
    for(int i=0;i<10;i++)
    {arr[i]=rand()%100;
    }
    QuickSort(arr,10);
    for(int i=0;i<10;i++)
    {
        cout<<arr[i]<<" ";
    }
    cout<<endl;
}
// //快速排序采用“分治”思想：先选取一个基准数，
// 通过一趟 partition 将数组划分为两部分，
// 使左边元素不大于基准数，右边元素不小于基准数。
// 然后分别对左右两个子区间递归执行同样的操作，
// 直到区间长度小于等于 1