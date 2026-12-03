#include <iostream>
#include <string>
#include <stack>
using namespace std;
//中缀转后缀，只考虑个位数

//比较符号优先级的
bool Priority(char ch,char topch)
{
    if((ch=='*'||ch=='/')&&(topch=='+'||topch=='-'))
    return true;
    if(topch=='('&&ch!=')')
        return true;
    return false;
}
string MiddleToEndExpr(string expr)
{
    string result;
    stack<char> s;

    for(char ch:expr)
    {
        if(ch>='0'&&ch<='9')
        {
            result.push_back(ch);
        }
           else for(;;)
        {
            if(s.empty()||ch=='(')
            {
                s.push(ch);
                break;
            } 
                    //比较符号优先级
                    char topch=s.top();
                    //Priority:true ch>topch
                    if(Priority(ch,topch))
                    {
                        s.push(ch);
                        break;
                    }
                    else
                    {
                        s.pop();//栈顶符号被保存在topch里，因此可以先出栈再输出
                        if(topch=='(')//如果遇见）则一直出栈，直到出到（,这个时候才能break,不要接着出(以下的栈元素了
                            break;
                        result.push_back(topch);//没遇见左括号，那么就一直把栈出完，然后把当前的ch重新进入else for(;;),然后进入s.empty()路线，也就是直接入栈
                    }
        }
    }  
        

    //for循环完后，如果符号栈还留存符号，直接输出到后缀表达式里
    while(!s.empty())
    {
        result.push_back(s.top());
        s.pop();
    }
    return result;
}
int main()
{
    cout<<MiddleToEndExpr("(1+2)*(3+4)")<<endl;
    cout<<MiddleToEndExpr("2+(4+6)/2+6/3")<<endl;
}