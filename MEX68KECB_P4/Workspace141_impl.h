const char* workspaceStatus141() {
    return tr("Session RAM - non persistante","RAM session - not persistent");
}
// UI transaction only; never accessed by the emulation worker.
bool workspaceBufferReady141() {
    if (!workspaceBuffer141)
    workspaceBuffer141=static_cast<uint8_t*>(heap_caps_malloc(Workspace141::Max,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    return workspaceBuffer141!=nullptr;
}
void workspaceLoad141() {
    if(!studioStore.mounted || !workspaceBufferReady141()) return;
    for(unsigned group=0;group<Workspace141::Groups;++group) {
        size_t n=0;
        if(!studioStore.load(Workspace141::FirstKey+group,workspaceBuffer141,Workspace141::Max,n)) continue;
        const bool ok=group==2 ? Workspace141::decodeProgress(workspaceBuffer141,n,academyProgress136.passed) :
        ensureCatalogues1321() && Workspace141::decodeList(group,workspaceBuffer141,n,fileCatalogues1321->lists[group]);
        if(ok) {
            if(group<2){
                auto& list=fileCatalogues1321->lists[group];
                for(unsigned i=0;i<list.count;)if(!FileOps143::projectPath(list.items[i].path))list.remove(i);
                else ++i;
            }
            workspace141.restored|=1u<<group;
        }
        else Serial.printf("[WORK141] rejected group=%u\n",group);
    }
}
void workspaceTick141() {
    // favorites, recents and learning progress remain in RAM this session.
    // Old FFat records may be read at boot; do not overwrite or migrate them.
    // A future explicit SD transaction will persist this metadata safely.
}
