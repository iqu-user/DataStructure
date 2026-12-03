#include <iostream>
using namespace std;
int BinarySearch(int arr[],int i,int j,int val)
{
    if(i>j)
    return -1;
    int mid=(i+j)/2;
    if(arr[mid]==val)
    {
        return mid;
    }
    else if(arr[mid]>val)
    {
        return BinarySearch(arr,i,mid-1,val);
    }
    else{
        return BinarySearch(arr,mid+1,j,val);
    }
}
int BinarySearch(int arr[],int size,int val)
{
    return BinarySearch(arr,0,size-1,val);
}
int main()
{
    int arr[]={12,25,34,39,45,57,63,78,82,96,100};
    int size=sizeof arr/sizeof arr[0];
    cout<<BinarySearch(arr,size,12);
    cout<<BinarySearch(arr,size,13);
    cout<<BinarySearch(arr,size,39);
    cout<<BinarySearch(arr,size,0);

}