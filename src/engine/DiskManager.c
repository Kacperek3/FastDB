#include "DiskManager.h"
#include <stdlib.h>
#include <string.h>

typedef struct {
    int magic;
    int page_size;
    int root_page_id;
    int num_pages;
} MasterRecord;

void Init_DiskManager(DiskManager *_this, int pageSize, int ramSize) {
    _this->_fileHandle = fopen(FILE_NAME, "rb+");
    _this->_readOps = 0;   
    _this->_writeOps = 0;  

    if (_this->_fileHandle == NULL) {
        _this->_fileHandle = fopen(FILE_NAME, "wb+");
        _this->_pageSize = pageSize;
        _this->_ramSize = ramSize;
        _this->_rootIndex = -1; 
        _this->_nextPageId = 1; 

        MasterRecord master = {0xBAD0, pageSize, -1, 1};
        fwrite(&master, sizeof(MasterRecord), 1, _this->_fileHandle);
        _this->_writeOps++;

        char *zeros = calloc(1, pageSize);
        fwrite(zeros, 1, pageSize - sizeof(MasterRecord), _this->_fileHandle);
        free(zeros);
        
        printf("[DISK] Utworzono nowa baze. PageSize: %d\n", pageSize);
    } else {
        MasterRecord master;
        fseek(_this->_fileHandle, 0, SEEK_SET);
        fread(&master, sizeof(MasterRecord), 1, _this->_fileHandle);
        _this->_readOps++;
        
        if (master.magic != 0xBAD0) {
            printf("[CRITICAL] Zly plik bazy!\n");
            exit(1);
        }

        _this->_pageSize = master.page_size;
        _this->_rootIndex = master.root_page_id;
        _this->_nextPageId = master.num_pages;
        _this->_ramSize = ramSize;
        printf("[DISK] Otwarto baze. Root: %d\n", _this->_rootIndex);
    }
}

void ReadPage(DiskManager *_this, int pageId, void *buffer) {
    long offset = (long)pageId * _this->_pageSize;
    fseek(_this->_fileHandle, offset, SEEK_SET);
    fread(buffer, _this->_pageSize, 1, _this->_fileHandle);
    _this->_readOps++; 
}

void WritePage(DiskManager *_this, int pageId, void *buffer) {
    long offset = (long)pageId * _this->_pageSize;
    fseek(_this->_fileHandle, offset, SEEK_SET);
    fwrite(buffer, _this->_pageSize, 1, _this->_fileHandle);
    _this->_writeOps++;
}

int AllocatePage(DiskManager *_this) {
    int newId = _this->_nextPageId++;
    char *zeros = calloc(1, _this->_pageSize);
    WritePage(_this, newId, zeros); 
    free(zeros);
    UpdateMasterHeader(_this);
    return newId;
}

void UpdateMasterHeader(DiskManager *_this) {
    MasterRecord master = {0xBAD0, _this->_pageSize, _this->_rootIndex, _this->_nextPageId};
    fseek(_this->_fileHandle, 0, SEEK_SET);
    fwrite(&master, sizeof(MasterRecord), 1, _this->_fileHandle);
    _this->_writeOps++;
}

void ResetDiskMetrics(DiskManager *_this) {
    _this->_readOps = 0;
    _this->_writeOps = 0;
}