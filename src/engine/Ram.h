#ifndef RAM_H
#define RAM_H

#include "DiskManager.h"
#include "Page.h" 

typedef struct RAM {
    char **_pages;      
    int *_pageIds;      
    int *_pinCount;     
    
    DiskManager *_diskManager;
    int _ramSize;       
} Ram;

void Init_Ram(Ram* ram, DiskManager* diskManager);
void Cleanup_Ram(Ram* ram);

char* GetPage(Ram* ram, int pageId);
void UnpinPage(Ram* ram, int pageId, int isDirty);

PageHeader* GetHeader(void* pageRaw);
LeafRecord* GetLeafRecord(void* pageRaw, int index);
int* GetInternalKey(void* pageRaw, int index, int pageSize);
int* GetInternalPtr(void* pageRaw, int index, int pageSize);

#endif