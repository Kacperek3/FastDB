#ifndef PAGE_H
#define PAGE_H

#define PAGE_TYPE_INTERNAL 0
#define PAGE_TYPE_LEAF     1

typedef struct {
    int page_type;       
    int is_dirty;        
    int item_count;      
    int parent_page_id;  
    int next_leaf_id;    
} PageHeader;

typedef struct {
    int key;
    int value; 
} LeafRecord;

#endif