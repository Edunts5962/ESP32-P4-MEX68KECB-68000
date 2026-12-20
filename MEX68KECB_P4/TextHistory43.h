#pragma once
#include <cstring>
#include "DraftHistory.h"
template<unsigned N> class TextHistory43 {
    struct Value {
        char text[N]{
        };
    };
    DraftHistory<Value> history;
    public:
    bool canUndo() const{
        return history.canUndo();
    }
    bool canRedo() const{
        return history.canRedo();
    }
    void clear(){
        history.clear();
    }
    void checkpoint(const char* text){
        Value v{
        };
        std::strncpy(v.text,text,N-1);
        history.checkpoint(v);
    }
    bool undo(char* text){
        Value v{
        };
        std::strncpy(v.text,text,N-1);
        if(!history.undo(v))return false;
        std::strcpy(text,v.text);
        return true;
    }
    bool redo(char* text){
        Value v{
        };
        std::strncpy(v.text,text,N-1);
        if(!history.redo(v))return false;
        std::strcpy(text,v.text);
        return true;
    }
};
