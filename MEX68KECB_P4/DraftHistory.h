#pragma once
// Six snapshots per direction, matching the history depth.
template<class T, unsigned N=6> class DraftHistory {
    T undo_[N]{
    }, redo_[N]{
    };
    unsigned u=0,r=0;
    static void push(T* a,unsigned& n,const T& v){
        if(n==N){
            for(unsigned i=1;i<N;i++)a[i-1]=a[i];
            --n;
        }
        a[n++]=v;
    }
    public:
    bool canUndo() const{
        return u!=0;
    }
    bool canRedo() const{
        return r!=0;
    }
    void clear(){
        u=r=0;
    }
    void checkpoint(const T& v){
        push(undo_,u,v);
        r=0;
    }
    bool undo(T& v){
        if(!u)return false;
        push(redo_,r,v);
        v=undo_[--u];
        return true;
    }
    bool redo(T& v){
        if(!r)return false;
        push(undo_,u,v);
        v=redo_[--r];
        return true;
    }
};
