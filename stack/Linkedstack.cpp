#include <iostream>
using namespace std;

class LinkStack
{
public:
    LinkStack():size_(0)
    {
        head_=new Node;//Node后加不加括号都行
    }
    ~LinkStack()
    {
        Node *p=head_;
        while (p!=nullptr)
        {
            head_=head_->next_;
            delete p;
            p=head_;
        }
    }
public:
//把链表头结点后面，第一个有效节点的位置当做栈顶位置
    void push(int val)
    {
        Node *node=new Node(val);
        node->next_=head_->next_;
        head_->next_=node;
        size_++;
    }//头插，不能尾插，尾插要遍历

    void pop()
    {
        if(head_->next_==nullptr)
            throw"stack is empty";
        Node *p=head_->next_;
        head_->next_=p->next_;
        delete p;
        size_--;
    }
    //获取栈顶元素
    int top()const
    {
        if(head_->next_==nullptr)
            throw"stack is empty";
        
            return head_->next_->data_;
    }
    bool empty()const
    {
        return head_->next_==nullptr;
    }
    int size()const
    {
        return size_;
    }
private:
    struct Node
    {   Node(int data=0):data_(data),next_(nullptr){}
        int data_;
        Node* next_;
    };
    Node* head_;
    int size_;
};

int main()
{
    int arr[]={12,4,56,7,89,31,53,75};
    LinkStack s;
    for(int v:arr)
    {
        s.push(v);
    }
    while(!s.empty())
    {
        cout<<s.top()<<" ";
        s.pop();
    }
    cout<<endl;
}