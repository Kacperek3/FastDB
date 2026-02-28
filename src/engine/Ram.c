#include "Ram.h"
#include <stdlib.h>
#include <string.h>

void Init_Ram(Ram* _this, DiskManager* diskManager){
    _this->_diskManager = diskManager;
    _this->_ramSize = diskManager->_ramSize; 

    _this->_pages = malloc(_this->_ramSize * sizeof(char*));
    _this->_pageIds = malloc(_this->_ramSize * sizeof(int));
    _this->_pinCount = malloc(_this->_ramSize * sizeof(int));

    for(int i = 0; i < _this->_ramSize; i++){
        _this->_pages[i] = malloc(diskManager->_pageSize);
        _this->_pageIds[i] = -1; 
        _this->_pinCount[i] = 0;
    }
}

void Cleanup_Ram(Ram* _this) {
    for(int i=0; i<_this->_ramSize; i++) {
        if(_this->_pageIds[i] != -1) {
            PageHeader* h = (PageHeader*)_this->_pages[i];
            if(h->is_dirty) {
                WritePage(_this->_diskManager, _this->_pageIds[i], _this->_pages[i]);
            }
        }
        free(_this->_pages[i]);
    }
    free(_this->_pages);
    free(_this->_pageIds);
    free(_this->_pinCount);
}

char* GetPage(Ram* _this, int pageId) {
    for(int i=0; i<_this->_ramSize; i++) {
        if(_this->_pageIds[i] == pageId) {
            _this->_pinCount[i]++;
            return _this->_pages[i];
        }
    }

    int frameToUse = -1;

    for(int i=0; i<_this->_ramSize; i++) {
        if(_this->_pageIds[i] == -1) {
            frameToUse = i;
            break;
        }
    }

    if (frameToUse == -1) {
        for(int i=0; i<_this->_ramSize; i++) {
            if(_this->_pinCount[i] == 0) {
                frameToUse = i;
                break;
            }
        }
    }

    if(frameToUse == -1) {
        printf("CRITICAL ERROR: RAM full and all pages pinned! (Increase Ram Size)\n");
        exit(1);
    }

    if(_this->_pageIds[frameToUse] != -1) {
        PageHeader* h = (PageHeader*)_this->_pages[frameToUse];
        if(h->is_dirty) {
            WritePage(_this->_diskManager, _this->_pageIds[frameToUse], _this->_pages[frameToUse]);
        }
    }

    ReadPage(_this->_diskManager, pageId, _this->_pages[frameToUse]);
    _this->_pageIds[frameToUse] = pageId;
    _this->_pinCount[frameToUse] = 1;

    return _this->_pages[frameToUse];
}

void UnpinPage(Ram* _this, int pageId, int isDirty) {
    for(int i=0; i<_this->_ramSize; i++) {
        if(_this->_pageIds[i] == pageId) {
            if(_this->_pinCount[i] > 0) _this->_pinCount[i]--;
            if(isDirty) {
                PageHeader* h = (PageHeader*)_this->_pages[i];
                h->is_dirty = 1;
            }
            return;
        }
    }
}

PageHeader* GetHeader(void* pageRaw) {
    return (PageHeader*)pageRaw;
}

LeafRecord* GetLeafRecord(void* pageRaw, int index) {
    char* bytes = (char*)pageRaw;
    return (LeafRecord*)(bytes + sizeof(PageHeader) + index * sizeof(LeafRecord));
}

int* GetInternalKey(void* pageRaw, int index, int pageSize) {
    char* bytes = (char*)pageRaw;
    int offset = sizeof(PageHeader) + sizeof(int) + index * (2 * sizeof(int));
    return (int*)(bytes + offset);
}

int* GetInternalPtr(void* pageRaw, int index, int pageSize) {
    char* bytes = (char*)pageRaw;
    int offset = sizeof(PageHeader) + index * (2 * sizeof(int));
    return (int*)(bytes + offset);
}