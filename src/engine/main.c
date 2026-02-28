#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "DiskManager.h"
#include "Ram.h"
#include "BTree.h"

void ClearInputBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) { }
}

int main(int argc, char* argv[]) {
    DiskManager disk;
    Ram ram;
    
    int pageSize = 512;
    int ramPages = 20; 
    int manualOrder = 0;
    int dbExists = 0;
    
    FILE* inputFile = stdin; 

    
    if (argc > 1) {
        inputFile = fopen(argv[1], "r");
        if (!inputFile) {
            printf("Nie mozna otworzyc pliku z komendami: %s\n", argv[1]);
            return 1;
        }
    }

    FILE* checkDb = fopen("data.bin", "rb");
    if (checkDb != NULL) {
        dbExists = 1;
        
        if (fread(&pageSize, sizeof(int), 1, checkDb) == 1) {
            printf("--------------------------------------------------\n");
            printf("[INIT] Wykryto istniejaca baze 'data.bin'.\n");
            printf("[INIT] Wczytano konfiguracje: PageSize = %d\n", pageSize);
            printf("[INIT] RAM ustawiono domyslnie na: %d stron\n", ramPages);
            printf("--------------------------------------------------\n");
        } else {
            dbExists = 0;
        }
        fclose(checkDb);
    } 
    
    if (!dbExists) {
        if (inputFile == stdin) {
            printf("--- TWORZENIE NOWEJ BAZY ---\n");
            printf("Podaj rozmiar strony (np. 512): ");
            if(scanf("%d", &pageSize) <= 0) pageSize = 512;
            
            printf("Podaj ilosc stron w RAM (np. 10): ");
            if(scanf("%d", &ramPages) <= 0) ramPages = 10;

            printf("Podaj MAX kluczy");
            if(scanf("%d", &manualOrder) <= 0) manualOrder = 0;
            
            ClearInputBuffer(); 
        } else {
            if(fscanf(inputFile, "%d %d %d", &pageSize, &ramPages, &manualOrder) != 3) {
                printf("BLAD: Tworze nowa baze, wiec plik wejsciowy musi zaczynac sie od 3 liczb konfiguracyjnych!\n");
                fclose(inputFile);
                return 1;
            }
            printf("--> Nowa baza z pliku: PageSize=%d, RAM=%d\n", pageSize, ramPages);
        }
    } else {
        
        if (inputFile != stdin) {
            int ignore1, ignore2, ignore3;
            long pos = ftell(inputFile);
            char firstLine[100];
            if (fgets(firstLine, sizeof(firstLine), inputFile)) {
                int dummy;
                if (sscanf(firstLine, "%d", &dummy) == 1) {
                    fseek(inputFile, pos, SEEK_SET); 
                    fscanf(inputFile, "%d %d %d", &ignore1, &ignore2, &ignore3);
                    printf("[INFO] Zignorowano naglowek w pliku tekstowym (baza juz istnieje).\n");
                } else {
                    fseek(inputFile, pos, SEEK_SET);
                }
            }
        }
    }

    if (inputFile == stdin) printf("Komendy: ADD k v, UPDATE k v, DELETE k, SEARCH k, PRINT, ALL, EXIT\n");

    Init_DiskManager(&disk, pageSize, ramPages);
    Init_Ram(&ram, &disk);
    
    if (manualOrder > 0) SetManualNodeLimit(manualOrder);

    char command[20];
    int key, val;

    while(1) {
        if (inputFile == stdin) printf("> ");
        
        if (fscanf(inputFile, "%s", command) != 1) break;

        ResetDiskMetrics(&disk);

        if(strcasecmp(command, "ADD") == 0) {
            if(fscanf(inputFile, "%d %d", &key, &val) == 2) {
                Insert(&ram, key, val);
            }
        }
        else if(strcasecmp(command, "UPDATE") == 0) {
            if(fscanf(inputFile, "%d %d", &key, &val) == 2) {
                UpdateRecord(&ram, key, val);
            }
        }
        else if(strcasecmp(command, "DELETE") == 0) {
            if(fscanf(inputFile, "%d", &key) == 1) {
                DeleteRecord(&ram, key);
            }
        } 
        else if(strcasecmp(command, "SEARCH") == 0) {
            if(fscanf(inputFile, "%d", &key) == 1) {
                int resVal;
                if(Search(&ram, key, &resVal)) {
                    printf("ZNALEZIONO: Key=%d, Val=%d\n", key, resVal);
                } else {
                    printf("NIE ZNALEZIONO klucza %d\n", key);
                }
            }
        }
        else if(strcasecmp(command, "PRINT") == 0) {
            DisplayTree(&ram);
        }
        else if(strcasecmp(command, "ALL") == 0) {
            PrintAll(&ram);
        }
        else if(strcasecmp(command, "EXIT") == 0) {
            break;
        }
        else {
        }

        if (disk._readOps > 0 || disk._writeOps > 0) {
             printf("[DISK OPS] Reads: %ld, Writes: %ld\n", disk._readOps, disk._writeOps);
             if (inputFile != stdin) printf("--------------------------------\n");
        }
    }

    if (inputFile != stdin) fclose(inputFile);
    Cleanup_Ram(&ram);
    return 0;
}