#ifndef DISK_MANAGER_H
#define DISK_MANAGER_H

#include <stdio.h>

#define FILE_NAME "data.bin"

typedef struct DiskManager {
    FILE * _fileHandle;
    int _pageSize;
    int _ramSize;
    int _rootIndex;
    int _nextPageId;
    
    long _readOps;
    long _writeOps;
} DiskManager;  

void Init_DiskManager(DiskManager *_this, int pageSize, int ramSize);
void ReadPage(DiskManager *_this, int pageId, void *buffer);
void WritePage(DiskManager *_this, int pageId, void *buffer);
int AllocatePage(DiskManager *_this);
void UpdateMasterHeader(DiskManager *_this);

void ResetDiskMetrics(DiskManager *_this);

#endif