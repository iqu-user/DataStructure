#include <iostream>
using namespace std;
#include <stdlib.h>
#include <time.h>
#include <vector>
//基数排序代码
//时间复杂度O（n） 空间复杂度O（n）
void RadixSort(int arr[],int size)
{
    int maxData=arr[0];
    for(int i=1;i<size;i++)
    {
        if(maxData<abs(arr[i]))
        {
            maxData=abs(arr[i]);
        }
        
    }
    int len=to_string(maxData).size();//得到最大数有几位数

    vector<vector<int>> vecs;
    int mod=10;
    int dev=1;

    for(int i=0;i<len;mod*=10,dev*=10,i++)
    {
        vecs.resize(20);//得到十个桶->二十个桶，为了能处理复数
        //0到9放负数，10到19放正数，因为负数比正数小

        for(int j=0;j<size;j++)
        {
            int index=arr[j]%mod/dev+10;//依此得到个十百千位数，至此就可以排负数了
            vecs[index].push_back(arr[j]);//放到相应的桶内
        }
        //依此遍历所有的桶，把元素拷贝回原始的数组当中
        int idx=0;
        for(auto vec:vecs)O(20)
        {
            for(int v:vec)O(n)
            {
                arr[idx++]=v;
            }
        }
        vecs.clear();//清空vecs，进而继续十位数字的运算
    }
}
int main()
{
    int arr[10];
    srand(time(0));
    for(int i=0;i<10;i++)
    {
        arr[i]=rand()%100*(-1);
    }
    RadixSort(arr,10);
    for(int i=0;i<10;i++)
    {
        cout<<arr[i]<<" ";
    }

}