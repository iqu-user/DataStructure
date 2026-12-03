//稳定，On^2

#include <iostream>
#include <stdlib.h>
#include <time.h>
//数据越趋于有序，那么插入排序的效率越高
using namespace std;
void InsertSort(int arr[],int size)
{   
    for(int i=1;i<size;i++)
    {
        int val=arr[i];
        int j=i-1;
        for(;j>=0;j--)
        {
            if(arr[j]<=val)
            {
                break;
            }
            arr[j+1]=arr[j];
        }
        arr[j+1]=val;
    }
}

int main()
{
    srand(time(0));
    int arr[10];
    for(int i=0;i<10;i++)
    {arr[i]=rand()%100;
    }
    InsertSort(arr,10);
    for(int i=0;i<10;i++)
    {
        cout<<arr[i]<<" ";
    }
    cout<<endl;
}
