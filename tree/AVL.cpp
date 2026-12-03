#include <iostream>
using namespace std;
#include<algorithm>
//AVL树 二叉平衡搜索树
//平衡树 增删查时间复杂度O（logn）  insert最多旋转2次，remove最多旋转O(logn)
template<typename T>
class AVLTree
{
public:

    AVLTree():root_(nullptr){}
    //AVL树的插入操作
    void insert(const T &val)
    {
        root_=insert(root_,val);
    }
    //删除操作
    void remove(const T &val)
    {
        root_=remove(root_,val);
    }

    private:
    struct Node 
    {   
        Node(T data=T())
            :data_(data)
            ,left_(nullptr)
            ,right_(nullptr)
            ,height_(1)//初始height为1
            {}
        T data_;
        Node *left_;
        Node *right_;
        int height_;//记录及诶单的高度值
    
    };

    //返回节点的高度值
    int height(Node *node)
    {
        return node==nullptr?0:node->height_;
    }
    //右旋转操作,以参数node为轴做右旋转操作，并把新的根节点返回
    Node *rightRotate(Node *node)
    {
        //旋转操作
        Node *child=node->left_;
        node->left_=child->right_;
        child->right_=node;
        //高度更新(左右旋转都一样)  先更新node 在更新child  因为较高的节点的长度更新依赖于较低的节点的高度
        node->height_=max(height(node->left_),height(node->right_))+1;
        child->height_=max(height(child->left_),height(child->right_))+1;
        //返回旋转后的子树新的根节点
        return child;
    }
    //右旋转操作,以参数node为轴做右旋转操作，并把新的根节点返回
    Node *leftRotate(Node *node)
    {
        //旋转操作
        Node *child=node->right_;
        node->right_=child->left_;
        child->left_=node;
        //高度更新(左右旋转都一样)  先更新node 在更新child  因为较高的节点的长度更新依赖于较低的节点的高度
        node->height_=max(height(node->left_),height(node->right_))+1;
        child->height_=max(height(child->left_),height(child->right_))+1;
        //返回旋转后的子树新的根节点
        return child;
    }
    //左平衡操作
    Node *leftBalance(Node *node)
    {
        node->left_=leftRotate(node->left_);
        //依然返回新的根节点
        return rightRotate(node);
    }
    //右平衡操作
    Node *rightBalance(Node *node)
    {   node->right_=leftRotate(node->right_);
        //依然返回新的根节点
        return leftRotate(node);
    }
    //AVL树的插入操作实现
    Node *insert(Node *node,const T &val)
    {
        if(node==nullptr)//递归结束，/找到插入的位置了
        {
            return new Node(val);
        }
        if(node->data_>val)//值小于当前节点，往左走
        {
            node->left_=insert(node->left_,val);
            //在递归回溯时判断节点是否失衡，node的左子树太高，node失衡
            //添加1
            if(height(node->left_)-height(node->right_)>1)
            {
                //也分两种情况左孩子的左子树高，左孩子的右子树高
                if(height(node->left_->left_)>=height(node->left_->right_))
                {
                    //节点失衡,左孩子的左子树太高
                    node=rightRotate(node);//要更新一下回溯节点

                }
                else
                {
                    //节点失衡，左孩子的右孩子太高
                    node=leftBalance(node);
                }
            }
        }
        else if(node->data_<val)
        {
            node->right_=insert(node->right_,val);
            //在递归回溯时判断节点是否失衡，node的右子树太高，node失衡
            //添加2
            if(height(node->right_)-height(node->left_)>1)
            {
                //也分两种情况右孩子的右子树高，右孩子的左子树高
                if(height(node->right_->right_)>=height(node->right_->left_))
                {
                    //节点失衡,右孩子的右子树太高
                    node=leftRotate(node);//要更新一下回溯节点

                }
                else
                {
                    //节点失衡，右孩子的左孩子太高
                    node=rightBalance(node);
                }
            }
        }
        else//两个相同的话就不插入了
        {

        }
        //添加3 因为子树中增加了新节点,在递归回溯时检测更新节点高度
        node->height_=max(height(node->left_),height(node->right_))+1;
        return node;//找到相同节点的话就直接向上回溯，不用向下递归了
    } 
    //删除操作实现
    Node *remove(Node *node,const T &val)
    {
        if(node==nullptr)
        {
            return nullptr;
        }
        if(node->data_>val)
        {
            node->left_=remove(node->left_,val);
            //左子树删除节点，可能导致右子树太高
            if(height(node->right_)-height(node->left_)>1)
            {
                if(height(node->right_->right_)>=height(node->right_->left_))
                {
                    //右孩子的右子树太高
                    node=leftRotate(node);//做左旋转操作
                }
                else
                {
                    //右孩子的左子树太高
                    node=rightBalance(node);
                }
            }
            
        }
        else if(node->data_<val)
        {
            node->right_=remove(node->right_,val);
            //右子树删除节点，可能导致左子树太高
            if(height(node->left_)-height(node->right_)>1)
            {
                if(height(node->left_->left_)>=height(node->left_->right_))
                {
                    //右孩子的右子树太高
                    node=rightRotate(node);
                }
                else
                {
                    //右孩子的左子树太高
                    node=leftBalance(node);
                }
            }
        }
        else//相等了表示找到了
        {
            //先处理右两个孩子的删除情况
            if(node->left_!=nullptr&&node->right_!=nullptr)
            {
                //为避免删除前驱或者后继节点造成节点失衡，谁高谁删除谁
                if(height(node->left_)>=height(node->right_))
                {
                    //删除前驱
                    Node *pre=node->left_;
                    while(pre->right_!=nullptr)
                    {
                        pre=pre->right_;
                    }
                    node->data_=pre->data_;
                    node->left_=remove(node->left_,pre->data_);//删前驱节点
                    //这后边就不用判断失衡了
                }
                else
                {
                    //删后继
                    Node *post=node->right_;
                    while(post->left_!=nullptr)
                    {
                        post=post->left_;
                    }
                    node->data_=post->data_;
                    node->right_=remove(node->right_,post->data_);
                }
            }
            else//删除节点最多有一个孩子
            {
                if(node->left_!=nullptr)
                {
                    Node *left_=node->left_;
                    delete node;
                    return left_;
                }
                else if(node->right_!=nullptr)
                {
                    Node *right_=node->right_;
                    delete node;
                    return right_;
                }
                else
                {
                    return nullptr;//删除节点没孩子
                }
            }
        }
        //更新节点高度
        node->height_=max(height(node->left_),height(node->right_))+1;

        return node;//递归回溯过程中，把当前节点给父节点返回
    }
    Node *root_;//指向根节点
};
int main()
{
    AVLTree<int>avl;
    for(int i=1;i<=10;i++)
    {
        avl.insert(i);
    }
    avl.remove(9);
    avl.remove(10);
    int a=1;
    return 0;
}