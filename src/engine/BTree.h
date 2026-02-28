#ifndef BTREE_H
#define BTREE_H

#include "Ram.h"

void SetManualNodeLimit(int maxItems);

int Search(Ram* ram, int key, int* valOut);

void Insert(Ram* ram, int key, int value);

void UpdateRecord(Ram* ram, int key, int newVal);

void DeleteRecord(Ram* ram, int key);

void DisplayTree(Ram* ram);
void PrintAll(Ram* ram);

#endif