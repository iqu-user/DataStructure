//同样可以用三数取中的方式优化
//因为如果全体数据都是有序的，时间复杂度过高，达到n^2
#include <iostream>
using namespace std;

//快排分割函数
int Partation(int arr[],int begin,int end)
{
    int val=arr[begin];
    int i=begin;
    int j=end;

    while(i<j)
    {   //先从右往左找第一个小于基准数的
        while(i<j&&arr[j]>val)
            j--;//如果一直大于，就j--
        if(i<j)
        {
            arr[i]=arr[j];
            i++;//找到的话就把这个数放到i的位置
        }
//现在该从i开始往右找第一个大于基准数的
        
        while(i<j&&arr[i]<val)
            i++;
        if(i<j)
        {
            arr[j]=arr[i];
            j--;//找到的话就把这个数放到i的位置
        }
    }

    arr[i]=val;
    return i;

}

//求top k的函数
void SelectTopK(int arr[],int begin,int end,int k)
{
    int pos=Partation(arr,begin,end);
    if(pos==k-1)//跟k-1比较,因为数组下标从0开始
    {
        return;
    }
    else if(pos>k-1)
    {
        //在左边继续进行快排分隔
        SelectTopK(arr,begin,pos-1,k);
    }
    else{
        SelectTopK(arr,pos+1,end,k);
    }
}


int main()
{
    int arr[]={64,45,52,80,66,68,0,2,18,75};
    int size=sizeof arr/sizeof arr[0];

    //求值最小的三个元素
    int k=3;
    SelectTopK(arr,0,size-1,k);
    for(int i=0;i<k;i++)//输出前k个数
    {
        cout<<arr[i]<<" ";
    }
}