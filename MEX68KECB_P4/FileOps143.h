#pragma once
#include "FileBrowser7.h"
#include "SafeSource1322.h"
#include "Workspace141.h"
// strict mutation scope; ROMs, directories, aliases and replacement excluded.
namespace FileOps143 {
    constexpr size_t Chunk = 4096;
    constexpr uint64_t CopyLimit = 1024u * 1024u;
    constexpr uint64_t DownloadLimit = 2u * 1024u * 1024u;
    inline bool readPath(const char* path) {
        if (!path || strlen(path) >= FileBrowser7::PathSize || !Workspace141::pathValid(path)) return false;
        for (const char* p = path + 1; *p;) {
            const char* end = strchr(p, '/');
            if (!end) end = p + strlen(p);
            if (*p == ' ' || end[-1] == ' ' || end[-1] == '.') return false;
            p = *end ? end + 1 : end;
        }
        return true;
    }
    inline bool projectPath(const char* path) {
        return path && (!strcmp(path,"/MEX68K") ||
        (!strncmp(path,"/MEX68K/",8) && readPath(path)));
    }
    inline bool simple(const char* p, size_t n, bool file) {
        if (!n || n > 48) return false;
        unsigned dots = 0;
        for (size_t i = 0; i < n; ++i) {
            char c = p[i];
            if (file && c == '.' && i && i + 1 < n && !dots) {
                ++dots;
                continue;
            }
            if (!SafeSource1322::letterDigit(c) && c != '_' && c != '-') return false;
        }
        return file ? dots == 1 : true;
    }
    inline bool mutablePath(const char* path) {
        if (!readPath(path)) return false;
        const char* roots[] = {
            "/MEX68K/asm/", "/MEX68K/basic/", "/MEX68K/s19/", "/MEX68K/tapes/basic/", "/MEX68K/tapes/"
        };
        const FileBrowser7::Kind kinds[] = {
            FileBrowser7::Asm, FileBrowser7::Basic, FileBrowser7::S19, FileBrowser7::Basic, FileBrowser7::Wav
        };
        for (unsigned i = 0; i < 5; ++i) {
            const size_t n = strlen(roots[i]);
            if (strncmp(path, roots[i], n)) continue;
            const char* p = path + n;
            while (const char* slash = strchr(p, '/')) {
                if (!simple(p, size_t(slash - p), false)) return false;
                p = slash + 1;
            }
            return simple(p, strlen(p), true) && FileBrowser7::kind(p) == kinds[i];
        }
        return false;
    }
    inline bool destination(const char* source, const char* name, char* out, size_t cap) {
        if (!mutablePath(source) || !name || !simple(name, strlen(name), true) || !out || !cap) return false;
        const char* leaf = strrchr(source, '/') + 1;
        if (strcasecmp(strrchr(leaf, '.'), strrchr(name, '.')) || !strcasecmp(leaf, name)) return false;
        const size_t prefix = size_t(leaf - source), n = strlen(name);
        if (prefix + n >= cap) return false;
        memcpy(out, source, prefix);
        memcpy(out + prefix, name, n + 1);
        return mutablePath(out);
    }
    inline bool folderDestination(const char* parent,const char* name,char* out,size_t cap) {
        if (!parent || !name || !out || !cap || !simple(name,strlen(name),false) || !readPath(parent)) return false;
        const char* roots[]={
            "/MEX68K/asm","/MEX68K/basic","/MEX68K/s19","/MEX68K/tapes"
        };
        bool allowed=false;
        for (const char* root:roots) {
            const size_t n=strlen(root);
            if (strncmp(parent,root,n) || (parent[n] && parent[n]!='/')) continue;
            const char* p=parent+n;
            allowed=true;
            while (*p) {
                ++p;
                const char* end=strchr(p,'/');
                if(!end)end=p+strlen(p);
                if(!simple(p,size_t(end-p),false)){
                    allowed=false;
                    break;
                }
                p=end;
            }
            if(allowed)break;
        }
        if (!allowed) return false;
        const size_t n=strlen(parent), m=strlen(name);
        if(n+1+m>=cap || n+1+m>=FileBrowser7::PathSize)return false;
        memcpy(out,parent,n);
        out[n]='/';
        memcpy(out+n+1,name,m+1);
        return true;
    }
    inline bool sourceDestination(bool basic,const char* parent,const char* name,char* out,size_t cap) {
        char rootPath[80];
        if (!SafeSource1322::destination(basic,name,rootPath,sizeof rootPath) || !parent || !out || !cap) return false;
        const char* root=basic?"/MEX68K/basic":"/MEX68K/asm";
        const size_t n=strlen(root);
        if(strncmp(parent,root,n)||(parent[n]&&parent[n]!='/'))return false;
        const int written=snprintf(out,cap,"%s/%s",parent,name);
        return written>0&&size_t(written)<cap&&mutablePath(out);
    }
    inline bool confirmedName(const char* source, const char* name) {
        return mutablePath(source) && name && !strcmp(strrchr(source, '/') + 1, name);
    }
}
