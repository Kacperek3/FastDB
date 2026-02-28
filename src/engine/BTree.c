#include "BTree.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


static int FORCED_MAX_ITEMS = 0; 

void SetManualNodeLimit(int maxItems) {
    FORCED_MAX_ITEMS = maxItems;
}
int GetMaxLeafRecords(int pageSize) {
    if (FORCED_MAX_ITEMS > 0) return FORCED_MAX_ITEMS;
    return (pageSize - sizeof(PageHeader)) / sizeof(LeafRecord);
}

int GetMaxInternalKeys(int pageSize) {
    if (FORCED_MAX_ITEMS > 0) return FORCED_MAX_ITEMS;
    int space = pageSize - sizeof(PageHeader) - sizeof(int); 
    return space / (sizeof(int) + sizeof(int));
}

int GetMinLeafRecords(int pageSize) {
    return (GetMaxLeafRecords(pageSize) + 1) / 2;
}

int GetMinInternalKeys(int pageSize) {
    return (GetMaxInternalKeys(pageSize) + 1) / 2;
}


int FindLeaf(Ram* ram, int key) {
    if (ram->_diskManager->_rootIndex == -1) return -1;

    int currentPageId = ram->_diskManager->_rootIndex;
    char* page = GetPage(ram, currentPageId);
    PageHeader* h = GetHeader(page);

    while (h->page_type == PAGE_TYPE_INTERNAL) {
        int i = 0;
        for (i = 0; i < h->item_count; i++) {
            int nodeKey = *GetInternalKey(page, i, 0);
            if (key < nodeKey) break;
        }
        int nextChild = *GetInternalPtr(page, i, 0);
        UnpinPage(ram, currentPageId, 0); 
        currentPageId = nextChild;
        page = GetPage(ram, currentPageId);
        h = GetHeader(page);
    }
    UnpinPage(ram, currentPageId, 0); 
    return currentPageId;
}

int GetNeighborIndex(char* parentPage, int childId) {
    PageHeader* h = GetHeader(parentPage);
    for(int i = 0; i <= h->item_count; i++) {
        if(*GetInternalPtr(parentPage, i, 0) == childId)
            return i;
    }
    return -1;
}


void InsertInternalSimple(Ram* ram, char* page, int key, int rightChildId) {
    PageHeader* h = GetHeader(page);
    int i = h->item_count - 1;
    while(i >= 0) {
        int currKey = *GetInternalKey(page, i, 0);
        if(currKey > key) {
            *GetInternalKey(page, i+1, 0) = currKey;
            *GetInternalPtr(page, i+2, 0) = *GetInternalPtr(page, i+1, 0);
            i--;
        } else break;
    }
    *GetInternalKey(page, i+1, 0) = key;
    *GetInternalPtr(page, i+2, 0) = rightChildId;
    h->item_count++;
    h->is_dirty = 1;
}

void UpdateChildrenParents(Ram* ram, int parentPageId, char* parentPage) {
    PageHeader* h = GetHeader(parentPage);
    for(int i = 0; i <= h->item_count; i++) {
        int childId = *GetInternalPtr(parentPage, i, 0);
        char* child = GetPage(ram, childId);
        GetHeader(child)->parent_page_id = parentPageId;
        GetHeader(child)->is_dirty = 1;
        UnpinPage(ram, childId, 1);
    }
}

void InsertIntoParent(Ram* ram, int leftPageId, int rightPageId, int key) {
    char* leftPage = GetPage(ram, leftPageId);
    PageHeader* leftH = GetHeader(leftPage);
    int parentId = leftH->parent_page_id;
    UnpinPage(ram, leftPageId, 0); 

    if (parentId == -1) {
        int newRootId = AllocatePage(ram->_diskManager);
        char* newRoot = GetPage(ram, newRootId);
        PageHeader* rootH = GetHeader(newRoot);
        rootH->page_type = PAGE_TYPE_INTERNAL;
        rootH->item_count = 1;
        rootH->parent_page_id = -1;
        rootH->is_dirty = 1;
        *GetInternalPtr(newRoot, 0, 0) = leftPageId;
        *GetInternalKey(newRoot, 0, 0) = key;
        *GetInternalPtr(newRoot, 1, 0) = rightPageId;
        
        char* l = GetPage(ram, leftPageId); GetHeader(l)->parent_page_id = newRootId; GetHeader(l)->is_dirty = 1; UnpinPage(ram, leftPageId, 1);
        char* r = GetPage(ram, rightPageId); GetHeader(r)->parent_page_id = newRootId; GetHeader(r)->is_dirty = 1; UnpinPage(ram, rightPageId, 1);
        
        ram->_diskManager->_rootIndex = newRootId;
        UpdateMasterHeader(ram->_diskManager);
        UnpinPage(ram, newRootId, 1);
        return;
    }
    // scenariusz 2 - rodzic ma miejsce
    char* parentPage = GetPage(ram, parentId);
    PageHeader* parentH = GetHeader(parentPage);
    int maxKeys = GetMaxInternalKeys(ram->_diskManager->_pageSize);

    if (parentH->item_count < maxKeys) {
        InsertInternalSimple(ram, parentPage, key, rightPageId);
        UnpinPage(ram, parentId, 1);
        return;
    }

    //scenariusz 3 - rodzic pęka
    int tempKeys[maxKeys + 1];
    int tempPtrs[maxKeys + 2];
    int tempCount = 0;
    for(int i=0; i < parentH->item_count; i++) {
        tempPtrs[i] = *GetInternalPtr(parentPage, i, 0);
        tempKeys[i] = *GetInternalKey(parentPage, i, 0);
        tempCount++;
    }
    tempPtrs[tempCount] = *GetInternalPtr(parentPage, tempCount, 0);
    
    int i = tempCount - 1;
    while(i >= 0) {
        if(tempKeys[i] > key) {
            tempKeys[i+1] = tempKeys[i];
            tempPtrs[i+2] = tempPtrs[i+1];
            i--;
        } else break;
    }
    tempKeys[i+1] = key;
    tempPtrs[i+2] = rightPageId;
    tempCount++; 

    int newParentId = AllocatePage(ram->_diskManager);
    char* newParentPage = GetPage(ram, newParentId);
    PageHeader* newParentH = GetHeader(newParentPage);
    newParentH->page_type = PAGE_TYPE_INTERNAL;
    newParentH->parent_page_id = parentH->parent_page_id;
    newParentH->is_dirty = 1;
    
    int splitIndex = tempCount / 2;
    int promoteKey = tempKeys[splitIndex];
    
    parentH->item_count = splitIndex;
    for(int k=0; k < splitIndex; k++) {
        *GetInternalPtr(parentPage, k, 0) = tempPtrs[k];
        *GetInternalKey(parentPage, k, 0) = tempKeys[k];
    }
    *GetInternalPtr(parentPage, splitIndex, 0) = tempPtrs[splitIndex]; 
    
    int destIdx = 0;
    for(int k = splitIndex + 1; k < tempCount; k++) {
        *GetInternalPtr(newParentPage, destIdx, 0) = tempPtrs[k];
        *GetInternalKey(newParentPage, destIdx, 0) = tempKeys[k];
        destIdx++;
    }
    *GetInternalPtr(newParentPage, destIdx, 0) = tempPtrs[tempCount]; 
    newParentH->item_count = destIdx;
    
    UpdateChildrenParents(ram, newParentId, newParentPage);
    UnpinPage(ram, parentId, 1);
    UnpinPage(ram, newParentId, 1);
    InsertIntoParent(ram, parentId, newParentId, promoteKey);
}

void SplitLeaf(Ram* ram, int leafPageId) {
    char* oldPage = GetPage(ram, leafPageId);
    PageHeader* oldH = GetHeader(oldPage);
    int newPageId = AllocatePage(ram->_diskManager);
    char* newPage = GetPage(ram, newPageId);
    PageHeader* newH = GetHeader(newPage);
    
    newH->page_type = PAGE_TYPE_LEAF;
    newH->parent_page_id = oldH->parent_page_id;
    newH->next_leaf_id = oldH->next_leaf_id;
    newH->is_dirty = 1;
    oldH->next_leaf_id = newPageId;
    oldH->is_dirty = 1;
    
    int total = oldH->item_count;
    int mid = total / 2;
    int moveCount = total - mid;
    int copyKey = GetLeafRecord(oldPage, mid)->key;
    
    for(int i=0; i<moveCount; i++) {
        LeafRecord* src = GetLeafRecord(oldPage, mid + i);
        LeafRecord* dst = GetLeafRecord(newPage, i);
        *dst = *src;
    }
    oldH->item_count = mid;
    newH->item_count = moveCount;
    
    UnpinPage(ram, leafPageId, 1);
    UnpinPage(ram, newPageId, 1);
    InsertIntoParent(ram, leafPageId, newPageId, copyKey);
}

void Insert(Ram* ram, int key, int value) {
    if(ram->_diskManager->_rootIndex == -1) {
        int rootId = AllocatePage(ram->_diskManager);
        char* page = GetPage(ram, rootId);
        PageHeader* h = GetHeader(page);
        h->page_type = PAGE_TYPE_LEAF;
        h->item_count = 0;
        h->is_dirty = 1;
        h->parent_page_id = -1;
        h->next_leaf_id = -1;
        ram->_diskManager->_rootIndex = rootId;
        UpdateMasterHeader(ram->_diskManager);
        UnpinPage(ram, rootId, 1);
    }
    int leafId = FindLeaf(ram, key);
    char* page = GetPage(ram, leafId);
    PageHeader* h = GetHeader(page);
    
    for(int i=0; i<h->item_count; i++) {
        if(GetLeafRecord(page, i)->key == key) {
            printf("[ERROR] Klucz %d juz istnieje!\n", key);
            UnpinPage(ram, leafId, 0);
            return;
        }
    }
    
    int maxRecs = GetMaxLeafRecords(ram->_diskManager->_pageSize);
    if(h->item_count < maxRecs) {
        int i = h->item_count - 1;
        while(i >= 0) {
            LeafRecord* rec = GetLeafRecord(page, i);
            if(rec->key > key) {
                LeafRecord* next = GetLeafRecord(page, i+1);
                *next = *rec;
                i--;
            } else break;
        }
        LeafRecord* target = GetLeafRecord(page, i+1);
        target->key = key;
        target->value = value;
        h->item_count++;
        h->is_dirty = 1;
        UnpinPage(ram, leafId, 1);
        printf("[OK] Wstawiono %d w lisciu %d\n", key, leafId);
    } else {
        UnpinPage(ram, leafId, 0); 
        SplitLeaf(ram, leafId);
        Insert(ram, key, value); 
    }
}


void DeleteEntry(Ram* ram, int pageId, int key);

void RemoveRecordFromLeaf(char* page, int key) {
    PageHeader* h = GetHeader(page);
    int i = 0;
    while(i < h->item_count && GetLeafRecord(page, i)->key != key) i++;
    if(i == h->item_count) return;

    for(int j = i; j < h->item_count - 1; j++) {
        *GetLeafRecord(page, j) = *GetLeafRecord(page, j+1);
    }
    h->item_count--;
    h->is_dirty = 1;
}

void RemoveFromInternal(char* page, int key) {
    PageHeader* h = GetHeader(page);
    int i = 0;
    while(i < h->item_count && *GetInternalKey(page, i, 0) != key) i++;
    if(i == h->item_count) return;

    for(int j = i; j < h->item_count - 1; j++) {
        *GetInternalKey(page, j, 0) = *GetInternalKey(page, j+1, 0);
        *GetInternalPtr(page, j+1, 0) = *GetInternalPtr(page, j+2, 0);
    }
    h->item_count--;
    h->is_dirty = 1;
}

void AdjustRoot(Ram* ram) {
    char* root = GetPage(ram, ram->_diskManager->_rootIndex);
    PageHeader* h = GetHeader(root);

    if (h->item_count == 0 && h->page_type == PAGE_TYPE_INTERNAL) {
        int newRootId = *GetInternalPtr(root, 0, 0);
        ram->_diskManager->_rootIndex = newRootId;
        UpdateMasterHeader(ram->_diskManager);
        
        char* newRoot = GetPage(ram, newRootId);
        GetHeader(newRoot)->parent_page_id = -1;
        GetHeader(newRoot)->is_dirty = 1;
        
        UnpinPage(ram, newRootId, 1);
        UnpinPage(ram, ram->_diskManager->_rootIndex, 0);
        printf("[INFO] Drzewo skrocilo sie. Nowy korzen: %d\n", newRootId);
    } else {
        UnpinPage(ram, ram->_diskManager->_rootIndex, 0);
    }
}

void MergeLeaves(Ram* ram, int leftPageId, int rightPageId, int parentId, int parentKey) {
    char* left = GetPage(ram, leftPageId);
    char* right = GetPage(ram, rightPageId);
    PageHeader* leftH = GetHeader(left);
    PageHeader* rightH = GetHeader(right);

    for(int i = 0; i < rightH->item_count; i++) {
        LeafRecord* src = GetLeafRecord(right, i);
        LeafRecord* dst = GetLeafRecord(left, leftH->item_count + i);
        *dst = *src;
    }
    leftH->item_count += rightH->item_count;
    leftH->next_leaf_id = rightH->next_leaf_id;
    leftH->is_dirty = 1;

    UnpinPage(ram, leftPageId, 1);
    UnpinPage(ram, rightPageId, 0);

    DeleteEntry(ram, parentId, parentKey);
}

void MergeInternal(Ram* ram, int leftPageId, int rightPageId, int parentId, int parentKey) {
    char* left = GetPage(ram, leftPageId);
    char* right = GetPage(ram, rightPageId);
    PageHeader* leftH = GetHeader(left);
    PageHeader* rightH = GetHeader(right);

    int separator = parentKey;

    *GetInternalKey(left, leftH->item_count, 0) = separator;
    leftH->item_count++;

    *GetInternalPtr(left, leftH->item_count, 0) = *GetInternalPtr(right, 0, 0);
    
    for(int i = 0; i < rightH->item_count; i++) {
        *GetInternalKey(left, leftH->item_count + i, 0) = *GetInternalKey(right, i, 0);
        *GetInternalPtr(left, leftH->item_count + i + 1, 0) = *GetInternalPtr(right, i+1, 0);
    }
    
    leftH->item_count += rightH->item_count;
    leftH->is_dirty = 1;
    
    UpdateChildrenParents(ram, leftPageId, left);

    UnpinPage(ram, leftPageId, 1);
    UnpinPage(ram, rightPageId, 0);

    DeleteEntry(ram, parentId, parentKey);
}

void DeleteEntry(Ram* ram, int pageId, int key) {
    char* page = GetPage(ram, pageId);
    PageHeader* h = GetHeader(page);

    if (h->page_type == PAGE_TYPE_LEAF) {
        RemoveRecordFromLeaf(page, key);// sprawdz to 
    } else {
        RemoveFromInternal(page, key);// sprawdz to 
    }

    if (h->parent_page_id == -1) { // wyjatek korzen sprawdzamy tylko czy ma chociaz jeden element
        UnpinPage(ram, pageId, 1); 
        AdjustRoot(ram); // sprawdz to 
        return;
    }

    int minKeys = (h->page_type == PAGE_TYPE_LEAF) ? GetMinLeafRecords(ram->_diskManager->_pageSize) : GetMinInternalKeys(ram->_diskManager->_pageSize);
    if (h->item_count >= minKeys) {
        UnpinPage(ram, pageId, 1);
        return;
    }
    // Etap 3
    int parentId = h->parent_page_id;
    char* parent = GetPage(ram, parentId);
    int myIdx = GetNeighborIndex(parent, pageId); 
    
    int leftSibId = (myIdx > 0) ? *GetInternalPtr(parent, myIdx - 1, 0) : -1; // bierzemy id lewego sasiada strony
    int rightSibId = (myIdx < GetHeader(parent)->item_count) ? *GetInternalPtr(parent, myIdx + 1, 0) : -1; // bierzemy id prawego sasiada strony
    
    int parentKeyIdx = (myIdx > 0) ? myIdx - 1 : 0; 
    int parentKey = *GetInternalKey(parent, parentKeyIdx, 0);
    
    UnpinPage(ram, parentId, 0); 

    
    // Etap 4 pozyczanie od sasiadow
    if (leftSibId != -1) {
        char* leftSib = GetPage(ram, leftSibId);
        if (GetHeader(leftSib)->item_count > minKeys) {
            if(h->page_type == PAGE_TYPE_LEAF) {
                LeafRecord* borrow = GetLeafRecord(leftSib, GetHeader(leftSib)->item_count - 1);
                for(int i=h->item_count; i>0; i--) *GetLeafRecord(page, i) = *GetLeafRecord(page, i-1);
                *GetLeafRecord(page, 0) = *borrow;
                h->item_count++;
                GetHeader(leftSib)->item_count--;
                GetHeader(leftSib)->is_dirty = 1;
                
                char* p = GetPage(ram, parentId);
                *GetInternalKey(p, myIdx-1, 0) = GetLeafRecord(page, 0)->key;
                UnpinPage(ram, parentId, 1);
                UnpinPage(ram, leftSibId, 1);
                UnpinPage(ram, pageId, 1);
                printf("[INFO] Borrow from Left Sibling\n");
                return;
            }
        }
        UnpinPage(ram, leftSibId, 0);
    }
    
    if (rightSibId != -1) {
        char* rightSib = GetPage(ram, rightSibId);
        if (GetHeader(rightSib)->item_count > minKeys) {
            if(h->page_type == PAGE_TYPE_LEAF) {
                LeafRecord* borrow = GetLeafRecord(rightSib, 0);
                *GetLeafRecord(page, h->item_count) = *borrow;
                h->item_count++;
                
                RemoveRecordFromLeaf(rightSib, borrow->key);
                
                char* p = GetPage(ram, parentId);
                *GetInternalKey(p, myIdx, 0) = GetLeafRecord(rightSib, 0)->key;
                
                UnpinPage(ram, parentId, 1);
                UnpinPage(ram, rightSibId, 1);
                UnpinPage(ram, pageId, 1);
                printf("[INFO] Borrow from Right Sibling\n");
                return;
            }
        }
        UnpinPage(ram, rightSibId, 0);
    }

    
    UnpinPage(ram, pageId, 1);

    if (leftSibId != -1) {
        printf("[INFO] Merge with Left Sibling (%d + %d)\n", leftSibId, pageId);
        if (h->page_type == PAGE_TYPE_LEAF)
            MergeLeaves(ram, leftSibId, pageId, parentId, parentKey);
        else
            MergeInternal(ram, leftSibId, pageId, parentId, parentKey);
    } else if (rightSibId != -1) {
        char* p = GetPage(ram, parentId);
        int rKey = *GetInternalKey(p, myIdx, 0);
        UnpinPage(ram, parentId, 0);

        printf("[INFO] Merge with Right Sibling (%d + %d)\n", pageId, rightSibId);
        if (h->page_type == PAGE_TYPE_LEAF)
            MergeLeaves(ram, pageId, rightSibId, parentId, rKey);
        else
            MergeInternal(ram, pageId, rightSibId, parentId, rKey);
    }
}

void DeleteRecord(Ram* ram, int key) {
    int leafId = FindLeaf(ram, key);
    if (leafId == -1) return;
    
    char* page = GetPage(ram, leafId);
    PageHeader* h = GetHeader(page);
    int found = 0;
    for(int i=0; i<h->item_count; i++) {
        if(GetLeafRecord(page, i)->key == key) found = 1;
    }
    UnpinPage(ram, leafId, 0);
    
    if(found) {
        DeleteEntry(ram, leafId, key);
        printf("[OK] Usunieto klucz %d (pelna obsluga Merge/Borrow)\n", key);
    } else {
        printf("[INFO] Klucz %d nie istnieje\n", key);
    }
}


void UpdateRecord(Ram* ram, int key, int newVal) {
    int leafId = FindLeaf(ram, key);
    if (leafId == -1) return;
    char* page = GetPage(ram, leafId);
    PageHeader* h = GetHeader(page);
    for(int i = 0; i < h->item_count; i++) {
        LeafRecord* rec = GetLeafRecord(page, i);
        if(rec->key == key) {
            rec->value = newVal;
            h->is_dirty = 1;
            printf("[OK] Zaktualizowano %d -> %d\n", key, newVal);
            UnpinPage(ram, leafId, 1);
            return;
        }
    }
    UnpinPage(ram, leafId, 0);
}

int Search(Ram* ram, int key, int* valOut) {
    int leafId = FindLeaf(ram, key);
    if(leafId == -1) return 0;
    char* page = GetPage(ram, leafId);
    PageHeader* h = GetHeader(page);
    int found = 0;
    int l = 0, r = h->item_count - 1;
    while(l <= r) {
        int m = (l+r)/2;
        LeafRecord* rec = GetLeafRecord(page, m);
        if(rec->key == key) { *valOut = rec->value; found = 1; break; }
        if(rec->key < key) l = m + 1; else r = m - 1;
    }
    UnpinPage(ram, leafId, 0);
    return found;
}

void PrintIndent(int level) { for (int i = 0; i < level; i++) printf("    "); if (level > 0) printf("|-- "); }

void PrintNodeVisual(Ram* ram, int pageId, int level) {
    char* page = GetPage(ram, pageId);
    PageHeader* h = GetHeader(page);
    PrintIndent(level);
    if (h->page_type == PAGE_TYPE_LEAF) {
        printf("\033[1;32m[LEAF ID:%d]\033[0m (Parent:%d, Next:%d) -> [ ", pageId, h->parent_page_id, h->next_leaf_id);
        for (int i = 0; i < h->item_count; i++) printf("%d:%d ", GetLeafRecord(page, i)->key, GetLeafRecord(page, i)->value);
        printf("]\n");
    } else {
        printf("\033[1;34m[INTERNAL ID:%d]\033[0m (Parent:%d) Keys: { ", pageId, h->parent_page_id);
        for (int i = 0; i < h->item_count; i++) printf("%d | ", *GetInternalKey(page, i, 0));
        printf("}\n");
        for (int i = 0; i <= h->item_count; i++) PrintNodeVisual(ram, *GetInternalPtr(page, i, 0), level + 1);
    }
    UnpinPage(ram, pageId, 0);
}

void DisplayTree(Ram* ram) {
    if (ram->_diskManager->_rootIndex == -1) { printf("Drzewo puste.\n"); return; }
    printf("\n\033[1;33m=== WIZUALIZACJA B+ DRZEWA ===\033[0m\n");
    PrintNodeVisual(ram, ram->_diskManager->_rootIndex, 0);
    printf("\n\033[1;33m==============================\033[0m\n");
}

void PrintAll(Ram* ram) {
    if(ram->_diskManager->_rootIndex == -1) return;
    int currId = ram->_diskManager->_rootIndex;
    char* page = GetPage(ram, currId);
    while(GetHeader(page)->page_type == PAGE_TYPE_INTERNAL) {
        int childId = *GetInternalPtr(page, 0, 0);
        UnpinPage(ram, currId, 0);
        currId = childId;
        page = GetPage(ram, currId);
    }
    printf("Zawartosc: ");
    while(currId != -1) {
        PageHeader* h = GetHeader(page);
        for(int i=0; i<h->item_count; i++) printf("(%d:%d) ", GetLeafRecord(page, i)->key, GetLeafRecord(page, i)->value);
        int nextId = h->next_leaf_id;
        UnpinPage(ram, currId, 0);
        currId = nextId;
        if(currId != -1) page = GetPage(ram, currId);
    }
    printf("\n");
}