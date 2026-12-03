#include <iostream>
#include <cmath>
#include<vector>
using namespace std;
int main(){
int n=0;
double i=0;
cin>>n;
cin>>i;
vector<double>vec;
double num;
for(int j=0;j<=n;j++)
{
    cin>>num;
    vec.push_back(num);
}
double sum=0;
int k=0;
for(auto it=vec.begin();it!=vec.end();it++)
{   
    sum+=(*it)*pow(1+i,-k);
    k++;
}
cout<<sum<<endl;
}