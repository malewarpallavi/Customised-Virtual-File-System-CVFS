//////////////////////////////////////////////////////////////////////////////
//                                                                          //
//  Author      : Pallavi Omprakash Malewar                                 //
//  Project     : Customised Virtual File System (CVFS)                     //
//  Description : A customised virtual file system simulation in C++        //
//                that implements inode management, file creation,          //
//                deletion, reading, writing, file permissions, file        //
//                descriptors, file offsets, and file metadata through      //
//                an interactive command-line interface.                    //
//                                                                          //
//////////////////////////////////////////////////////////////////////////////


#include <iostream>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace std;

#define MAXFILESIZE 100
#define MAXOPENEDFILES 20
#define MAXINODE 5

#define READ 1
#define WRITE 2

#define REGULARFILE 1

#define START 0
#define CURRENT 1
#define END 2

#define EXECUTE_SUCCESS 0
#define ERR_INVALID_PARAMETER -1
#define ERR_NO_INODES -2
#define ERR_FILE_ALREADY_EXIST -3
#define ERR_FILE_NOT_EXIST -4
#define ERR_PERMISSION_DENIED -5
#define ERR_INSUFFICIENT_SPACE -6
#define ERR_INSUFFICIENT_DATA -7

struct SuperBlock {
    int totalInodes;
    int freeInodes;
};

typedef struct Inode {
    char fileName[50];
    int inodeNumber;
    int fileSize;
    int actualFileSize;
    int fileType;
    int linkCount;
    int permission;
    char *buffer;
    struct Inode *next;
} INODE, *PINODE;

typedef struct FileTable {
    int readOffset;
    int writeOffset;
    int mode;
    PINODE ptrInode;
} FILETABLE, *PFILETABLE;

struct UAREA {
    char processName[50];
    PFILETABLE UFDT[MAXOPENEDFILES];
};

SuperBlock superobj;
PINODE head = NULL;
UAREA uareaobj;

void InitialiseSuperblock() {
    superobj.totalInodes = MAXINODE;
    superobj.freeInodes = MAXINODE;
    cout << "Marvellous CVFS : Superblock initialised successfully\n";
}

void CreateDILB() {
    PINODE temp = NULL;
    for (int i = 1; i <= MAXINODE; i++) {
        PINODE newn = new INODE;
        newn->inodeNumber = i;
        newn->fileSize = 0;
        newn->actualFileSize = 0;
        newn->linkCount = 0;
        newn->permission = 0;
        newn->fileType = 0;
        newn->buffer = NULL;
        newn->next = NULL;

        if (head == NULL) {
            head = newn;
            temp = head;
        } else {
            temp->next = newn;
            temp = temp->next;
        }
    }
    cout << "Marvellous CVFS : DILB created successfully\n";
}

void InitialiseUAREA() {
    strcpy(uareaobj.processName, "Myexe");
    for (int i = 0; i < MAXOPENEDFILES; i++) {
        uareaobj.UFDT[i] = NULL;
    }
    cout << "Marvellous CVFS : UAREA initialised successfully\n";
}

void StartInitialisation() {
    cout << "Boot process of Operating System done\n";
    InitialiseSuperblock();
    CreateDILB();
    InitialiseUAREA();
    cout << "Marvellous CVFS : Initialisation complete\n";
}

bool IsFileExists(char *name) {
    PINODE temp = head;
    while (temp != NULL) {
        if (strcmp(name, temp->fileName) == 0 && temp->fileType == REGULARFILE) {
            return true;
        }
        temp = temp->next;
    }
    return false;
}

int CreateFile(char *name, int permission) {
    if (name == NULL) return ERR_INVALID_PARAMETER;
    if (permission < 1 || permission > 3) return ERR_INVALID_PARAMETER;
    if (superobj.freeInodes == 0) return ERR_NO_INODES;
    if (IsFileExists(name)) return ERR_FILE_ALREADY_EXIST;

    PINODE temp = head;
    while (temp != NULL) {
        if (temp->fileType == 0) break;
        temp = temp->next;
    }
    if (temp == NULL) return ERR_NO_INODES;

    int i;
    for (i = 0; i < MAXOPENEDFILES; i++) {
        if (uareaobj.UFDT[i] == NULL) break;
    }
    if (i == MAXOPENEDFILES) {
        cout << "Unable to create file: max opened file limit reached\n";
        return -1;
    }

    uareaobj.UFDT[i] = (PFILETABLE)malloc(sizeof(FILETABLE));
    uareaobj.UFDT[i]->readOffset = 0;
    uareaobj.UFDT[i]->writeOffset = 0;
    uareaobj.UFDT[i]->mode = permission;
    uareaobj.UFDT[i]->ptrInode = temp;

    strcpy(temp->fileName, name);
    temp->fileSize = MAXFILESIZE;
    temp->actualFileSize = 0;
    temp->fileType = REGULARFILE;
    temp->linkCount = 1;
    temp->permission = permission;
    temp->buffer = (char *)malloc(MAXFILESIZE);

    superobj.freeInodes--;
    return i;
}

int UnlinkFile(char *name) {
    if (name == NULL) return ERR_INVALID_PARAMETER;
    if (!IsFileExists(name)) return ERR_FILE_NOT_EXIST;

    for (int i = 0; i < MAXOPENEDFILES; i++) {
        if (uareaobj.UFDT[i] != NULL &&
            strcmp(uareaobj.UFDT[i]->ptrInode->fileName, name) == 0) {

            free(uareaobj.UFDT[i]->ptrInode->buffer);
            uareaobj.UFDT[i]->ptrInode->buffer = NULL;
            uareaobj.UFDT[i]->ptrInode->fileSize = 0;
            uareaobj.UFDT[i]->ptrInode->actualFileSize = 0;
            uareaobj.UFDT[i]->ptrInode->linkCount = 0;
            uareaobj.UFDT[i]->ptrInode->permission = 0;
            uareaobj.UFDT[i]->ptrInode->fileType = 0;

            free(uareaobj.UFDT[i]);
            uareaobj.UFDT[i] = NULL;

            superobj.freeInodes++;
            return EXECUTE_SUCCESS;
        }
    }
    return ERR_FILE_NOT_EXIST;
}

void ls_file() {
    PINODE temp = head;
    while (temp != NULL) {
        if (temp->fileType != 0) cout << temp->fileName << "\n";
        temp = temp->next;
    }
}

int stat_file(char *name) {
    if (name == NULL) return ERR_INVALID_PARAMETER;
    if (!IsFileExists(name)) return ERR_FILE_NOT_EXIST;

    PINODE temp = head;
    while (temp != NULL) {
        if (strcmp(name, temp->fileName) == 0 && temp->fileType != 0) {
            cout << "---- Statistical Information ----\n";
            cout << "File name       : " << temp->fileName << "\n";
            cout << "File size       : " << temp->fileSize << "\n";
            cout << "Actual size     : " << temp->actualFileSize << "\n";
            cout << "Link count      : " << temp->linkCount << "\n";
            cout << "Permission code : " << temp->permission << "\n";
            cout << "----------------------------------\n";
        }
        temp = temp->next;
    }
    return EXECUTE_SUCCESS;
}

int write_file(int fd, char *data, int size) {
    if (fd < 0 || fd >= MAXOPENEDFILES) return ERR_INVALID_PARAMETER;
    if (uareaobj.UFDT[fd] == NULL) return ERR_FILE_NOT_EXIST;
    if (uareaobj.UFDT[fd]->ptrInode->permission < WRITE) return ERR_PERMISSION_DENIED;
    if ((MAXFILESIZE - uareaobj.UFDT[fd]->writeOffset) < size) return ERR_INSUFFICIENT_SPACE;

    strncpy(uareaobj.UFDT[fd]->ptrInode->buffer + uareaobj.UFDT[fd]->writeOffset, data, size);
    uareaobj.UFDT[fd]->writeOffset += size;
    uareaobj.UFDT[fd]->ptrInode->actualFileSize += size;

    return size;
}

int read_file(int fd, char *data, int size) {
    if (fd < 0 || fd >= MAXOPENEDFILES) return ERR_INVALID_PARAMETER;
    if (data == NULL || size <= 0) return ERR_INVALID_PARAMETER;
    if (uareaobj.UFDT[fd] == NULL) return ERR_FILE_NOT_EXIST;
    if (uareaobj.UFDT[fd]->ptrInode->permission < READ) return ERR_PERMISSION_DENIED;
    if ((uareaobj.UFDT[fd]->ptrInode->actualFileSize - uareaobj.UFDT[fd]->readOffset) < size)
        return ERR_INSUFFICIENT_DATA;

    strncpy(data, uareaobj.UFDT[fd]->ptrInode->buffer + uareaobj.UFDT[fd]->readOffset, size);
    data[size] = '\0';
    uareaobj.UFDT[fd]->readOffset += size;

    return size;
}

// lseek: repositions the read or write offset within an open file
int lseek_file(int fd, int offset, int whence) {
    if (fd < 0 || fd >= MAXOPENEDFILES) return ERR_INVALID_PARAMETER;
    if (uareaobj.UFDT[fd] == NULL) return ERR_FILE_NOT_EXIST;

    int newOffset;
    if (whence == START) {
        newOffset = offset;
    } else if (whence == CURRENT) {
        newOffset = uareaobj.UFDT[fd]->readOffset + offset;
    } else if (whence == END) {
        newOffset = uareaobj.UFDT[fd]->ptrInode->actualFileSize + offset;
    } else {
        return ERR_INVALID_PARAMETER;
    }

    if (newOffset < 0 || newOffset > uareaobj.UFDT[fd]->ptrInode->fileSize)
        return ERR_INVALID_PARAMETER;

    uareaobj.UFDT[fd]->readOffset = newOffset;
    uareaobj.UFDT[fd]->writeOffset = newOffset;
    return newOffset;
}

void CleanupAll() {
    PINODE temp = head;
    while (temp != NULL) {
        PINODE toDelete = temp;
        temp = temp->next;
        if (toDelete->buffer != NULL) free(toDelete->buffer);
        delete toDelete;
    }
    for (int i = 0; i < MAXOPENEDFILES; i++) {
        if (uareaobj.UFDT[i] != NULL) free(uareaobj.UFDT[i]);
    }
}

void DisplayHelp() {
    cout << "-----------------------------------------------------\n";
    cout << "creat <name> <perm>   : create a new file (perm: 1=R 2=W 3=RW)\n";
    cout << "unlink <name>         : delete a file\n";
    cout << "stat <name>           : show file info\n";
    cout << "ls                    : list all files\n";
    cout << "write <fd>            : write data (prompts for input)\n";
    cout << "read <fd> <size>      : read data\n";
    cout << "lseek <fd> <offset> <whence> : reposition offset (0=START 1=CURRENT 2=END)\n";
    cout << "clear                 : clear screen\n";
    cout << "exit                  : quit\n";
    cout << "-----------------------------------------------------\n";
}

int main() {
    char str[80];
    char command[5][80];
    char inputBuffer[MAXFILESIZE];
    int iCount, iRet;

    StartInitialisation();
    cout << "\n---- Marvellous CVFS Started Successfully ----\n";

    while (1) {
        cout << "\nMarvellous CVFS > ";
        if (fgets(str, sizeof(str), stdin) == NULL) break;

        iCount = sscanf(str, "%s %s %s %s", command[0], command[1], command[2], command[3]);
        if (iCount <= 0) continue;

        if (strcmp(command[0], "exit") == 0) {
            cout << "Deallocating all resources...\n";
            CleanupAll();
            break;
        }
        else if (strcmp(command[0], "help") == 0) {
            DisplayHelp();
        }
        else if (strcmp(command[0], "clear") == 0) {
            system("clear");
        }
        else if (strcmp(command[0], "ls") == 0) {
            ls_file();
        }
        else if (strcmp(command[0], "unlink") == 0 && iCount == 2) {
            iRet = UnlinkFile(command[1]);
            cout << (iRet == EXECUTE_SUCCESS ? "Unlink successful\n" : "Error: file not found\n");
        }
        else if (strcmp(command[0], "stat") == 0 && iCount == 2) {
            iRet = stat_file(command[1]);
            if (iRet == ERR_FILE_NOT_EXIST) cout << "Error: file not found\n";
        }
        else if (strcmp(command[0], "write") == 0 && iCount == 2) {
            cout << "Enter data to write:\n";
            fgets(inputBuffer, MAXFILESIZE, stdin);
            iRet = write_file(atoi(command[1]), inputBuffer, strlen(inputBuffer) - 1);
            if (iRet < 0) cout << "Error writing to file (code " << iRet << ")\n";
            else cout << iRet << " bytes written\n";
        }
        else if (strcmp(command[0], "creat") == 0 && iCount == 3) {
            iRet = CreateFile(command[1], atoi(command[2]));
            if (iRet < 0) cout << "Error creating file (code " << iRet << ")\n";
            else cout << "File created with FD: " << iRet << "\n";
        }
        else if (strcmp(command[0], "read") == 0 && iCount == 3) {
            int size = atoi(command[2]);
            char *emptyBuffer = (char *)malloc(size + 1);
            iRet = read_file(atoi(command[1]), emptyBuffer, size);
            if (iRet < 0) cout << "Error reading file (code " << iRet << ")\n";
            else cout << "Data read: " << emptyBuffer << "\n";
            free(emptyBuffer);
        }
        else if (strcmp(command[0], "lseek") == 0 && iCount == 4) {
            iRet = lseek_file(atoi(command[1]), atoi(command[2]), atoi(command[3]));
            if (iRet < 0) cout << "Error: invalid lseek parameters\n";
            else cout << "New offset: " << iRet << "\n";
        }
        else {
            cout << "Command not found. Type 'help' for options.\n";
        }
    }

    return 0;
}