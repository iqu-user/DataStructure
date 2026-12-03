//不稳定，如序列5 5 3
#include <iostream>
#include <stdlib.h>
#include <time.h>

using namespace std;

void ChoiceSort(int arr[],int size)
{      
    for(int i=0;i<size-1;i++)
    {
        int min=arr[i];
        int k=i;
        for(int j=i+1;j<size;j++)
        {
            if(arr[j]<min)
            {
                min=arr[j];
                k=j;
            }
        }
        //找到后面序列中的最小值，交换
        if(k!=i)
        {
            int tmp=arr[i];
            arr[i]=arr[k];
            arr[k]=tmp;
        }
    }    
}

int main()
{
    srand(time(0));
    int arr[10];
    for(int i=0;i<10;i++)
    {arr[i]=rand()%100+1;
    }
    ChoiceSort(arr,10);
    for(int i=0;i<10;i++)
    {
        cout<<arr[i]<<" ";
    }
    cout<<endl;
}
