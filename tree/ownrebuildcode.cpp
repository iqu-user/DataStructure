#include <stdlib.h>
#include <stdio.h>
#define N 30
//以下是我独自写完并调试完成的代码，用于通过后序和中序序列推出前序序列。与BST中的rebuild不同点主要是，我的for(int i=0;i<n;i++)每次都要把后序序列整个遍历一遍
typedef struct Node
{
    int data;
    struct Node *lchild,*rchild;
}BiTree;
int n;
BiTree *ansBiTree(int l,int r,int ino[],int posto[])
{    //给4传进去，然后在中序序列找4，找到后，分割为两部分，
    //判断root位置的前一个在哪里
    if(l==r){BiTree *node_=(BiTree *)malloc(sizeof(BiTree));
            node_->data=ino[l];
            node_->lchild=NULL;
            node_->rchild=NULL;
            return node_;}
    if(r<l)
    {
        return NULL;
    }
    
    

    //传进来这个位置之后，我们找根节点的位置在哪里
    //int cnt=0;
    int rootpos;
    int num;
    for(int i=0;i<n;i++)
        {
            for(int j=l;j<=r;j++)
                {
                    if(posto[i]==ino[j])
                    {    
                        num=ino[j];//找in中谁在最前面，num记录ino的数据
                        rootpos=j;
                        //cnt++;
                        //if(cnt==(r-l+1)){break;}break不出来外面的大循环
                    }
                }
        }

    // int rootpos;
    // for(int i=l;i<r;i++)
    //     {
    //         if(ino[i]==root->data)
    //         {
    //             rootpos=i;
    //             break;
    //         }
    //     }
    
    BiTree *bit=(BiTree *)malloc(sizeof(BiTree));
    bit->data=num;

    bit->lchild=ansBiTree(l,rootpos-1,ino,posto);
    bit->rchild=ansBiTree(rootpos+1,r,ino,posto);
    return bit;
}
int cntt=0;
void* preorder(BiTree *root)
{   
    if(root!=NULL){
        printf("%d",root->data);
        cntt++;
        if(cntt!=n){printf(" ");}
     preorder(root->lchild);
     preorder(root->rchild);
}
}
int main()
{   
    scanf("%d",&n);
    int postorder[N];
    int inorder[N];
    for(int i=0;i<n;i++)
        {
            scanf("%d",&postorder[i]);
        }
    for(int i=0;i<n;i++)
        {
            scanf("%d",&inorder[i]);
        }
    BiTree *tree=ansBiTree(0,n-1,inorder,postorder);
    printf("Preorder: ");
    preorder(tree);
    
}