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
//  Supported   : creat/create, open, close, read, write, lseek, chmod,     //
//                stat, fstat, ls, ls -l, rm/unlink, cat, help, clear, exit //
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

// Permission bits (can be combined: 3 = READ | WRITE)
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
#define ERR_MAX_OPEN_FILES -8

struct SuperBlock 
{
    int totalInodes;
    int freeInodes;
};

typedef struct Inode 
{
    char fileName[50];
    int inodeNumber;
    int fileSize;        // allocated size
    int actualFileSize;  // bytes actually written
    int fileType;
    int linkCount;
    int permission;
    char *buffer;
    struct Inode *next;
} INODE, *PINODE;

typedef struct FileTable 
{
    int readOffset;
    int writeOffset;
    int mode;            // mode this descriptor was opened with
    PINODE ptrInode;
} FILETABLE, *PFILETABLE;

struct UAREA 
{
    char processName[50];
    PFILETABLE UFDT[MAXOPENEDFILES];
};

SuperBlock superobj;
PINODE head = NULL;
UAREA uareaobj;

//////////////////////////////////////////////////////////////////////////////
// Initialisation
//////////////////////////////////////////////////////////////////////////////

void InitialiseSuperblock() 
{
    superobj.totalInodes = MAXINODE;
    superobj.freeInodes = MAXINODE;
    cout << "Marvellous CVFS : Superblock initialised successfully\n";
}

void CreateDILB() 
{
    PINODE temp = NULL;
    for (int i = 1; i <= MAXINODE; i++) 
    {
        PINODE newn = new INODE;
        newn->fileName[0] = '\0';          // FIX: was uninitialised
        newn->inodeNumber = i;
        newn->fileSize = 0;
        newn->actualFileSize = 0;
        newn->linkCount = 0;
        newn->permission = 0;
        newn->fileType = 0;
        newn->buffer = NULL;
        newn->next = NULL;

        if (head == NULL) 
        {
            head = newn;
            temp = head;
        } 
        else 
        {
            temp->next = newn;
            temp = temp->next;
        }
    }
    cout << "Marvellous CVFS : DILB created successfully\n";
}

void InitialiseUAREA() 
{
    strcpy(uareaobj.processName, "Myexe");
    for (int i = 0; i < MAXOPENEDFILES; i++) 
    {
        uareaobj.UFDT[i] = NULL;
    }
    cout << "Marvellous CVFS : UAREA initialised successfully\n";
}

void StartInitialisation() 
{
    cout << "Boot process of Operating System done\n";
    InitialiseSuperblock();
    CreateDILB();
    InitialiseUAREA();
    cout << "Marvellous CVFS : Initialisation complete\n";
}

//////////////////////////////////////////////////////////////////////////////
// Helpers
//////////////////////////////////////////////////////////////////////////////

PINODE GetInode(const char *name) 
{
    PINODE temp = head;
    while (temp != NULL) 
    {
        if (temp->fileType == REGULARFILE && strcmp(name, temp->fileName) == 0)
            return temp;
        temp = temp->next;
    }
    return NULL;
}

bool IsFileExists(char *name) 
{
    return GetInode(name) != NULL;
}

int GetFreeFD() 
{
    for (int i = 0; i < MAXOPENEDFILES; i++) 
    {
        if (uareaobj.UFDT[i] == NULL) return i;
    }
    return -1;
}

int AllocateFD(PINODE inode, int mode) 
{
    int i = GetFreeFD();
    if (i == -1) return ERR_MAX_OPEN_FILES;

    uareaobj.UFDT[i] = (PFILETABLE)malloc(sizeof(FILETABLE));
    uareaobj.UFDT[i]->readOffset = 0;
    uareaobj.UFDT[i]->writeOffset = 0;
    uareaobj.UFDT[i]->mode = mode;
    uareaobj.UFDT[i]->ptrInode = inode;
    return i;
}

void PrintError(int code) 
{
    switch (code) {
        case ERR_INVALID_PARAMETER:   cout << "Error: invalid parameter\n"; break;
        case ERR_NO_INODES:           cout << "Error: no free inodes\n"; break;
        case ERR_FILE_ALREADY_EXIST:  cout << "Error: file already exists\n"; break;
        case ERR_FILE_NOT_EXIST:      cout << "Error: file does not exist / invalid fd\n"; break;
        case ERR_PERMISSION_DENIED:   cout << "Error: permission denied\n"; break;
        case ERR_INSUFFICIENT_SPACE:  cout << "Error: insufficient space in file\n"; break;
        case ERR_INSUFFICIENT_DATA:   cout << "Error: insufficient data in file\n"; break;
        case ERR_MAX_OPEN_FILES:      cout << "Error: max opened file limit reached\n"; break;
        default:                      cout << "Error (code " << code << ")\n"; break;
    }
}

void PermString(int perm, char *out) 
{
    out[0] = (perm & READ) ? 'r' : '-';
    out[1] = (perm & WRITE) ? 'w' : '-';
    out[2] = '\0';
}

//////////////////////////////////////////////////////////////////////////////
// File operations
//////////////////////////////////////////////////////////////////////////////

// creat: creates a file and opens it, returns fd
int CreateFile(char *name, int permission) 
{
    if (name == NULL) return ERR_INVALID_PARAMETER;
    if (permission < 1 || permission > 3) return ERR_INVALID_PARAMETER;
    if (superobj.freeInodes == 0) return ERR_NO_INODES;
    if (IsFileExists(name)) return ERR_FILE_ALREADY_EXIST;

    PINODE temp = head;
    while (temp != NULL) 
    {
        if (temp->fileType == 0) break;
        temp = temp->next;
    }
    if (temp == NULL) return ERR_NO_INODES;

    int fd = AllocateFD(temp, permission);
    if (fd < 0) return fd;

    strncpy(temp->fileName, name, sizeof(temp->fileName) - 1);
    temp->fileName[sizeof(temp->fileName) - 1] = '\0';
    temp->fileSize = MAXFILESIZE;
    temp->actualFileSize = 0;
    temp->fileType = REGULARFILE;
    temp->linkCount = 1;
    temp->permission = permission;
    temp->buffer = (char *)malloc(MAXFILESIZE);
    memset(temp->buffer, 0, MAXFILESIZE);

    superobj.freeInodes--;
    return fd;
}

// open: opens an existing file with the requested mode, returns fd
int open_file(char *name, int mode) 
{
    if (name == NULL) return ERR_INVALID_PARAMETER;
    if (mode < 1 || mode > 3) return ERR_INVALID_PARAMETER;

    PINODE inode = GetInode(name);
    if (inode == NULL) return ERR_FILE_NOT_EXIST;

    // requested mode must be allowed by the inode's permission
    if ((mode & inode->permission) != mode) return ERR_PERMISSION_DENIED;

    int fd = AllocateFD(inode, mode);
    if (fd >= 0) inode->linkCount++;   // one more open reference
    return fd;
}

// close: releases the file table entry for this fd
int close_file(int fd) 
{
    if (fd < 0 || fd >= MAXOPENEDFILES) return ERR_INVALID_PARAMETER;
    if (uareaobj.UFDT[fd] == NULL) return ERR_FILE_NOT_EXIST;

    PINODE inode = uareaobj.UFDT[fd]->ptrInode;
    if (inode->linkCount > 1) inode->linkCount--;   // keep at least 1 while file exists

    free(uareaobj.UFDT[fd]);
    uareaobj.UFDT[fd] = NULL;
    return EXECUTE_SUCCESS;
}

// unlink / rm: deletes the file (works whether or not it is open)
int UnlinkFile(char *name) 
{
    if (name == NULL) return ERR_INVALID_PARAMETER;

    PINODE inode = GetInode(name);
    if (inode == NULL) return ERR_FILE_NOT_EXIST;

    // close every descriptor that points to this inode
    for (int i = 0; i < MAXOPENEDFILES; i++) 
    {
        if (uareaobj.UFDT[i] != NULL && uareaobj.UFDT[i]->ptrInode == inode) 
        {
            free(uareaobj.UFDT[i]);
            uareaobj.UFDT[i] = NULL;
        }
    }

    free(inode->buffer);
    inode->buffer = NULL;
    inode->fileName[0] = '\0';
    inode->fileSize = 0;
    inode->actualFileSize = 0;
    inode->linkCount = 0;
    inode->permission = 0;
    inode->fileType = 0;

    superobj.freeInodes++;
    return EXECUTE_SUCCESS;
}

// chmod: change permission of a file
int chmod_file(char *name, int permission) 
{
    if (name == NULL) return ERR_INVALID_PARAMETER;
    if (permission < 1 || permission > 3) return ERR_INVALID_PARAMETER;

    PINODE inode = GetInode(name);
    if (inode == NULL) return ERR_FILE_NOT_EXIST;

    inode->permission = permission;
    return EXECUTE_SUCCESS;
}

void ls_file() 
{
    PINODE temp = head;
    bool any = false;
    while (temp != NULL) 
    {
        if (temp->fileType != 0) 
        { 
            cout << temp->fileName << "\n"; any = true; 
        }
        temp = temp->next;
    }
    if (!any) cout << "(no files)\n";
}

// ls -l: long listing
void ls_long() 
{
    PINODE temp = head;
    bool any = false;
    char p[3];
    cout << "Inode  Perm  Links  Size  Name\n";
    while (temp != NULL) 
    {
        if (temp->fileType != 0) 
        {
            PermString(temp->permission, p);
            cout << temp->inodeNumber << "      " << p << "    "
                 << temp->linkCount << "      " << temp->actualFileSize
                 << "     " << temp->fileName << "\n";
            any = true;
        }
        temp = temp->next;
    }
    if (!any) cout << "(no files)\n";
}

static void PrintInodeInfo(PINODE temp) 
{
    char p[3];
    PermString(temp->permission, p);
    cout << "---- Statistical Information ----\n";
    cout << "File name       : " << temp->fileName << "\n";
    cout << "Inode number    : " << temp->inodeNumber << "\n";
    cout << "File size       : " << temp->fileSize << "\n";
    cout << "Actual size     : " << temp->actualFileSize << "\n";
    cout << "Link count      : " << temp->linkCount << "\n";
    cout << "Permission      : " << temp->permission << " (" << p << ")\n";
}

int stat_file(char *name) 
{
    if (name == NULL) return ERR_INVALID_PARAMETER;
    PINODE temp = GetInode(name);
    if (temp == NULL) return ERR_FILE_NOT_EXIST;

    PrintInodeInfo(temp);
    cout << "----------------------------------\n";
    return EXECUTE_SUCCESS;
}

// fstat: stat by file descriptor
int fstat_file(int fd) 
{
    if (fd < 0 || fd >= MAXOPENEDFILES) return ERR_INVALID_PARAMETER;
    if (uareaobj.UFDT[fd] == NULL) return ERR_FILE_NOT_EXIST;

    PrintInodeInfo(uareaobj.UFDT[fd]->ptrInode);
    cout << "Read offset     : " << uareaobj.UFDT[fd]->readOffset << "\n";
    cout << "Write offset    : " << uareaobj.UFDT[fd]->writeOffset << "\n";
    cout << "----------------------------------\n";
    return EXECUTE_SUCCESS;
}

int write_file(int fd, char *data, int size) 
{
    if (fd < 0 || fd >= MAXOPENEDFILES) return ERR_INVALID_PARAMETER;
    if (data == NULL || size <= 0) return ERR_INVALID_PARAMETER;
    if (uareaobj.UFDT[fd] == NULL) return ERR_FILE_NOT_EXIST;

    PFILETABLE ft = uareaobj.UFDT[fd];
    // FIX: bit checks on both the open mode and the inode permission
    if (!(ft->mode & WRITE) || !(ft->ptrInode->permission & WRITE))
        return ERR_PERMISSION_DENIED;
    if ((MAXFILESIZE - ft->writeOffset) < size) return ERR_INSUFFICIENT_SPACE;

    memcpy(ft->ptrInode->buffer + ft->writeOffset, data, size);   // FIX: memcpy
    ft->writeOffset += size;

    // FIX: size is the furthest byte written, not a running sum
    if (ft->writeOffset > ft->ptrInode->actualFileSize)
        ft->ptrInode->actualFileSize = ft->writeOffset;

    return size;
}

int read_file(int fd, char *data, int size) 
{
    if (fd < 0 || fd >= MAXOPENEDFILES) return ERR_INVALID_PARAMETER;
    if (data == NULL || size <= 0) return ERR_INVALID_PARAMETER;
    if (uareaobj.UFDT[fd] == NULL) return ERR_FILE_NOT_EXIST;

    PFILETABLE ft = uareaobj.UFDT[fd];
    // FIX: READ was never enforced before
    if (!(ft->mode & READ) || !(ft->ptrInode->permission & READ))
        return ERR_PERMISSION_DENIED;
    if ((ft->ptrInode->actualFileSize - ft->readOffset) < size)
        return ERR_INSUFFICIENT_DATA;

    memcpy(data, ft->ptrInode->buffer + ft->readOffset, size);
    data[size] = '\0';
    ft->readOffset += size;

    return size;
}

// lseek: repositions the offset within an open file
int lseek_file(int fd, int offset, int whence) 
{
    if (fd < 0 || fd >= MAXOPENEDFILES) return ERR_INVALID_PARAMETER;
    if (uareaobj.UFDT[fd] == NULL) return ERR_FILE_NOT_EXIST;

    PFILETABLE ft = uareaobj.UFDT[fd];
    int newOffset;

    if (whence == START) 
    {
        newOffset = offset;
    } 
    else if (whence == CURRENT) 
    {
        // FIX: use the offset that matches how the file was opened
        int base = (ft->mode & READ) ? ft->readOffset : ft->writeOffset;
        newOffset = base + offset;
    } 
    else if (whence == END) 
    {
        newOffset = ft->ptrInode->actualFileSize + offset;
    } 
    else 
    {
        return ERR_INVALID_PARAMETER;
    }

    if (newOffset < 0 || newOffset > ft->ptrInode->fileSize)
        return ERR_INVALID_PARAMETER;

    ft->readOffset = newOffset;
    ft->writeOffset = newOffset;
    return newOffset;
}

// cat: print whole contents of a file
int cat_file(char *name) 
{
    PINODE inode = GetInode(name);
    if (inode == NULL) return ERR_FILE_NOT_EXIST;
    if (!(inode->permission & READ)) return ERR_PERMISSION_DENIED;

    if (inode->actualFileSize > 0)
        cout.write(inode->buffer, inode->actualFileSize);
    cout << "\n";
    return EXECUTE_SUCCESS;
}

void CleanupAll() 
{
    PINODE temp = head;
    while (temp != NULL) 
    {
        PINODE toDelete = temp;
        temp = temp->next;
        if (toDelete->buffer != NULL) free(toDelete->buffer);
        delete toDelete;
    }
    head = NULL;
    for (int i = 0; i < MAXOPENEDFILES; i++) 
    {
        if (uareaobj.UFDT[i] != NULL) 
        {
            free(uareaobj.UFDT[i]);
            uareaobj.UFDT[i] = NULL;
        }
    }
}

void DisplayHelp() 
{
    cout << "-----------------------------------------------------\n";
    cout << "creat <name> <perm>          : create + open a file (perm: 1=R 2=W 3=RW)\n";
    cout << "open <name> <mode>           : open existing file, returns fd (1=R 2=W 3=RW)\n";
    cout << "close <fd>                   : close an open file descriptor\n";
    cout << "write <fd>                   : write data (prompts for input)\n";
    cout << "read <fd> <size>             : read data\n";
    cout << "lseek <fd> <offset> <whence> : reposition offset (0=START 1=CURRENT 2=END)\n";
    cout << "chmod <name> <perm>          : change file permission\n";
    cout << "stat <name>                  : show file info\n";
    cout << "fstat <fd>                   : show file info by descriptor\n";
    cout << "ls                           : list all files\n";
    cout << "ls -l                        : long listing\n";
    cout << "cat <name>                   : print file contents\n";
    cout << "rm <name> | unlink <name>    : delete a file\n";
    cout << "clear                        : clear screen\n";
    cout << "exit                         : quit\n";
    cout << "-----------------------------------------------------\n";
}

//////////////////////////////////////////////////////////////////////////////
// Shell
//////////////////////////////////////////////////////////////////////////////

int main() 
{
    char str[80];
    char command[4][80];
    char inputBuffer[MAXFILESIZE];
    int iCount, iRet;

    StartInitialisation();
    cout << "\n---- Marvellous CVFS Started Successfully ----\n";

    while (1) 
    {
        cout << "\nMarvellous CVFS > ";
        if (fgets(str, sizeof(str), stdin) == NULL) break;

        iCount = sscanf(str, "%79s %79s %79s %79s",
                        command[0], command[1], command[2], command[3]);
        if (iCount <= 0) continue;

        if (strcmp(command[0], "exit") == 0) 
        {
            cout << "Deallocating all resources...\n";
            CleanupAll();
            break;
        }
        else if (strcmp(command[0], "help") == 0) 
        {
            DisplayHelp();
        }
        else if (strcmp(command[0], "clear") == 0) 
        {
            system("clear");
        }
        else if (strcmp(command[0], "ls") == 0 && iCount == 1) 
        {
            ls_file();
        }
        else if (strcmp(command[0], "ls") == 0 && iCount == 2 &&
                 strcmp(command[1], "-l") == 0) 
                 {
            ls_long();
        }
        else if ((strcmp(command[0], "unlink") == 0 || strcmp(command[0], "rm") == 0)
                 && iCount == 2) 
                 {
            iRet = UnlinkFile(command[1]);
            if (iRet == EXECUTE_SUCCESS) cout << "File deleted successfully\n";
            else PrintError(iRet);
        }
        else if (strcmp(command[0], "stat") == 0 && iCount == 2) 
        {
            iRet = stat_file(command[1]);
            if (iRet != EXECUTE_SUCCESS) PrintError(iRet);
        }
        else if (strcmp(command[0], "fstat") == 0 && iCount == 2) 
        {
            iRet = fstat_file(atoi(command[1]));
            if (iRet != EXECUTE_SUCCESS) PrintError(iRet);
        }
        else if (strcmp(command[0], "cat") == 0 && iCount == 2) 
        {
            iRet = cat_file(command[1]);
            if (iRet != EXECUTE_SUCCESS) PrintError(iRet);
        }
        else if (strcmp(command[0], "chmod") == 0 && iCount == 3) 
        {
            iRet = chmod_file(command[1], atoi(command[2]));
            if (iRet == EXECUTE_SUCCESS) cout << "Permission changed successfully\n";
            else PrintError(iRet);
        }
        else if (strcmp(command[0], "open") == 0 && iCount == 3) 
        {
            iRet = open_file(command[1], atoi(command[2]));
            if (iRet < 0) PrintError(iRet);
            else cout << "File opened with FD: " << iRet << "\n";
        }
        else if (strcmp(command[0], "close") == 0 && iCount == 2) 
        {
            iRet = close_file(atoi(command[1]));
            if (iRet == EXECUTE_SUCCESS) cout << "File closed successfully\n";
            else PrintError(iRet);
        }
        else if (strcmp(command[0], "write") == 0 && iCount == 2) 
        {
            cout << "Enter data to write:\n";
            if (fgets(inputBuffer, MAXFILESIZE, stdin) == NULL) continue;   // FIX: NULL check
            int len = strlen(inputBuffer);
            if (len > 0 && inputBuffer[len - 1] == '\n') len--;
            iRet = write_file(atoi(command[1]), inputBuffer, len);
            if (iRet < 0) PrintError(iRet);
            else cout << iRet << " bytes written\n";
        }
        else if ((strcmp(command[0], "creat") == 0 || strcmp(command[0], "create") == 0)
                 && iCount == 3) 
        {
            iRet = CreateFile(command[1], atoi(command[2]));
            if (iRet < 0) PrintError(iRet);
            else cout << "File created with FD: " << iRet << "\n";
        }
        else if (strcmp(command[0], "read") == 0 && iCount == 3) 
        {
            int size = atoi(command[2]);
            if (size <= 0 || size > MAXFILESIZE) 
            {          
                // FIX: validate before malloc
                cout << "Error: size must be between 1 and " << MAXFILESIZE << "\n";
                continue;
            }
            char *emptyBuffer = (char *)malloc(size + 1);
            iRet = read_file(atoi(command[1]), emptyBuffer, size);
            if (iRet < 0) PrintError(iRet);
            else cout << "Data read: " << emptyBuffer << "\n";
            free(emptyBuffer);
        }
        else if (strcmp(command[0], "lseek") == 0 && iCount == 4) 
        {
            iRet = lseek_file(atoi(command[1]), atoi(command[2]), atoi(command[3]));
            if (iRet < 0) PrintError(iRet);
            else cout << "New offset: " << iRet << "\n";
        }
        else 
        {
            cout << "Command not found. Type 'help' for options.\n";
        }
    }

    return 0;
}