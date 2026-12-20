#pragma once
#include "FreeTextEditor.h"
#include "StudioStore42.h"
#include <stddef.h>
// Payload formats independent of pointers, size_t width and editor history.
namespace StudioDraft42 {
    struct Free {
        char name[80];
        char text[FreeTextEditor::Capacity+1];
        uint32_t cursor, top, left, zoom;
    };
    static_assert(sizeof(Free)<=StudioStore42::Max,"free draft too large");
    inline bool nameValid(const char* name) {
        if (!name || !*name || strlen(name)>=80) return false;
        for (;*name;++name) if ((unsigned char)*name<32 || (unsigned char)*name>=127) return false;
        return true;
    }
    inline void pack(Free& out, const FreeTextEditor& e) {
        memset(&out,0,sizeof out);
        snprintf(out.name,sizeof out.name,"%s",e.draft.name);
        memcpy(out.text,e.draft.text,e.length()+1);
        out.cursor=e.draft.cursor;
        out.top=e.top;
        out.left=e.left;
        out.zoom=e.zoom;
    }
    // Same persistent record; only name and source determine automatic dirty state.
    inline uint32_t contentChecksum(const Free& in) {
        return StudioStore42::checksum(&in, offsetof(Free, cursor));
    }
    inline bool valid(const Free& in) {
        return memchr(in.name,0,sizeof in.name)&&nameValid(in.name)&&memchr(in.text,0,sizeof in.text)&&FreeTextEditor::valid(in.text)&&in.cursor<=strlen(in.text)&&in.zoom<5&&in.top<=8192&&in.left<=32768;
    }
    inline bool unpack(const Free& in, FreeTextEditor& e) {
        if(!valid(in)||!e.assign(in.text,in.name))return false;
        e.move(in.cursor);
        e.zoom=in.zoom;
        e.top=in.top<e.rows()?in.top:0;
        e.left=in.left;
        return true;
    }
}
