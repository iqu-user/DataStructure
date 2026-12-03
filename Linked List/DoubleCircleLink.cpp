#include <iostream>
using namespace std;
struct Node{

    Node(int data=0)
        :data_(data),
        next_(nullptr),
        pre_(nullptr)
    {}
    int data_;
    Node *next_;
    Node *pre_;
};
class DoubleCircleLink{
public:
    DoubleCircleLink()
    {
        head_=new Node();
        head_->next_=head_;
        head_->pre_=head_;
    }
    ~DoubleCircleLink()
    {
        Node *p=head_->next_;//循环链表是headnext，其他是head
        while(p!=head_)
        {
            head_->next_=p->next_;
            p->next_->pre_=head_;
            delete p;
            p=head_->next_;
        }
        delete head_;
        head_=nullptr;
    }
    void InsertHead(int val)
    {
        Node *p=new Node(val);
        p->next_=head_->next_;//1  2  3  4
        p->pre_=head_;
        head_->next_->pre_=p;
        head_->next_=p;
    }
    void InsertTail(int val)
    {
        Node *p=head_->pre_;
        Node *q=new Node(val);
        q->pre_=p;
        q->next_=head_;
        p->next_=q;
        head_->pre_=q;

    }
    void Remove(int val)
    {
        Node*p=head_->next_;
        while(p!=head_)
        {
            if(p->data_==val)
            {   
                Node *q=p;
                p->pre_->next_=p->next_;
                p->next_->pre_=p->pre_;
                delete p;
                p=q->next_;
                return;
            }
            else
            {
                p=p->next_;
            }
        }

    }
        bool Find(int val)
    {
        Node *p=head_->next_;
        while(p!=head_)
        {
            if(p->data_==val)
            {
                return true;
            }
            else{
                p=p->next_;
            }
        }
        return false;
    }
//链表节点输出函数
    void Show()
    {
        Node *p=head_->next_;
        while(p!=head_)
        {
            cout<<p->data_<<" ";
            p=p->next_;
        }
        cout<<endl;
    }


private:
    Node *head_;
};

int main()
{
    DoubleCircleLink dlink;
    dlink.InsertTail(20);
    dlink.InsertTail(12);
    dlink.InsertTail(78);
    dlink.InsertTail(32);
    dlink.InsertTail(27);
    dlink.InsertTail(90);
    dlink.Show();
    dlink.InsertHead(200);
    dlink.Show();
    dlink.Remove(200);
    dlink.Show();
    dlink.Find(90);
}