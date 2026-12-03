//Onlogn
//空间复杂度取最大为On,他是logn+n得到的，取最大


//需要额外的内存空间把两个小段的序列合并成大段有序的序列
#include <iostream>
#include <stdlib.h>
#include <time.h>

using namespace std;

void Merge(int arr[],int l,int m,int r)
{
    int *p=new int[r-1+1];
    int idx=0;
    int i=l;
    int j=m+1;
    while(i<=m&&j<=r)
    {
        if(arr[i]<=arr[j])//小于等于可以保证稳定性
        {
            p[idx++]=arr[i++];
        }
        else{
            p[idx++]=arr[j++];
        }
    }
    while(i<=m)
    {
        p[idx++]=arr[i++];
    }
    while(j<=r)
    {
        p[idx++]=arr[j++];
    }
    //再把合并好的大段有序结果拷贝到arr
    for(i=l,j=0;i<=r;i++,j++)
    {
        arr[i]=p[j];
    }
    delete[]p;
}
//归并排序递归接口
void MergeSort(int arr[],int begin,int end)
{
    //递归结束的条件
    if(begin>=end)
    {
        return;
    }
    int mid=(begin+end)/2;
    //先递
    MergeSort(arr,begin,mid);
    MergeSort(arr,mid+1,end);
    //在归并   把两个小段有序地序列合并成大段
    Merge(arr,begin,mid,end);
}
void MergeSort(int arr[],int size)
{   
    MergeSort(arr,0,size-1);
}

int main()
{
    srand(time(0));
    int arr[10];
    for(int i=0;i<10;i++)
    {arr[i]=rand()%100;
    }
    MergeSort(arr,10);
    for(int i=0;i<10;i++)
    {
        cout<<arr[i]<<" ";
    }
    cout<<endl;
}
// //归并排序采用“分治”思想：先不断将数组从中间拆分成两个子区间，
// 直到每个区间只有一个元素。
// 然后将两个已经有序的子区间逐一比较、
// 合并成更大的有序区间，最终得到完整的有序数组。
