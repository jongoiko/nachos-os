// filesys.cc 
//	Routines to manage the overall operation of the file system.
//	Implements routines to map from textual file names to files.
//
//	Each file in the file system has:
//	   A file header, stored in a sector on disk 
//		(the size of the file header data structure is arranged
//		to be precisely the size of 1 disk sector)
//	   A number of data blocks
//	   An entry in the file system directory
//
// 	The file system consists of several data structures:
//	   A bitmap of free disk sectors (cf. bitmap.h)
//	   A directory of file names and file headers
//
//      Both the bitmap and the directory are represented as normal
//	files.  Their file headers are located in specific sectors
//	(sector 0 and sector 1), so that the file system can find them 
//	on bootup.
//
//	The file system assumes that the bitmap and directory files are
//	kept "open" continuously while Nachos is running.
//
//	For those operations (such as Create, Remove) that modify the
//	directory and/or bitmap, if the operation succeeds, the changes
//	are written immediately back to disk (the two files are kept
//	open during all this time).  If the operation fails, and we have
//	modified part of the directory and/or bitmap, we simply discard
//	the changed version, without writing it back to disk.
//
// 	Our implementation at this point has the following restrictions:
//
//	   there is no synchronization for concurrent accesses
//	   files have a fixed size, set when the file is created
//	   files cannot be bigger than about 3KB in size
//	   there is no hierarchical directory structure, and only a limited
//	     number of files can be added to the system
//	   there is no attempt to make the system robust to failures
//	    (if Nachos exits in the middle of an operation that modifies
//	    the file system, it may corrupt the disk)
//
// Copyright (c) 1992-1993 The Regents of the University of California.
// All rights reserved.  See copyright.h for copyright notice and limitation 
// of liability and disclaimer of warranty provisions.

#include "copyright.h"

#include "disk.h"
#include "bitmap.h"
#include "directory.h"
#include "filehdr.h"
#include <cstdio>
#include <cstring>
#include "filesys.h"

// Sectors containing the file headers for the bitmap of free sectors,
// and the directory of files.  These file headers are placed in well-known 
// sectors, so that they can be located on boot-up.
#define FreeMapSector 		0
#define DirectorySector 	1

// Initial file sizes for the bitmap and directory; until the file system
// supports extensible files, the directory size sets the maximum number 
// of files that can be loaded onto the disk.
#define FreeMapFileSize 	(NumSectors / BitsInByte)
#define NumDirEntries 		10
#define DirectoryFileSize 	(sizeof(DirectoryEntry) * NumDirEntries)

//----------------------------------------------------------------------
// FileSystem::FileSystem
// 	Initialize the file system.  If format = TRUE, the disk has
//	nothing on it, and we need to initialize the disk to contain
//	an empty directory, and a bitmap of free sectors (with almost but
//	not all of the sectors marked as free).  
//
//	If format = FALSE, we just have to open the files
//	representing the bitmap and the directory.
//
//	"format" -- should we initialize the disk?
//----------------------------------------------------------------------

FileSystem::FileSystem(bool format)
{ 
    ASSERT(sizeof(FileHeader) == SectorSize);
    DEBUG('f', "Initializing the file system.\n");
    DEBUG('f', "Maximum file size is %u bytes.\n", FileHeader::MaximumFileSizeBytes());
    lock = new Semaphore("global file system semaphore", 1);
    for (int i = 0; i < MAX_SYSTEM_OPEN_FILES; i++) {
        openFiles[i] = NULL;
        refcounts[i] = 0;
    }
    if (format) {
        BitMap *freeMap = new BitMap(NumSectors);
        Directory *directory = new Directory(NumDirEntries);
	FileHeader *mapHdr = new FileHeader();
	FileHeader *dirHdr = new FileHeader();
    dirHdr->isDirectory = true;

        DEBUG('f', "Formatting the file system.\n");

    // First, allocate space for FileHeaders for the directory and bitmap
    // (make sure no one else grabs these!)
	freeMap->Mark(FreeMapSector);	    
	freeMap->Mark(DirectorySector);

    // Second, allocate space for the data blocks containing the contents
    // of the directory and bitmap files.  There better be enough space!

	ASSERT(mapHdr->Allocate(freeMap, FreeMapFileSize));
	ASSERT(dirHdr->Allocate(freeMap, DirectoryFileSize));

    // Flush the bitmap and directory FileHeaders back to disk
    // We need to do this before we can "Open" the file, since open
    // reads the file header off of disk (and currently the disk has garbage
    // on it!).

        DEBUG('f', "Writing headers back to disk.\n");
	mapHdr->WriteBack(FreeMapSector);    
	dirHdr->WriteBack(DirectorySector);

    // OK to open the bitmap and directory files now
    // The file system operations assume these two files are left open
    // while Nachos is running.

        freeMapFile = new OpenFile(FreeMapSector);
        directoryFile = new OpenFile(DirectorySector);
    
    // The root directory is its own parent
    directory->Add(".", DirectorySector);
    directory->Add("..", DirectorySector);
     
    // Once we have the files "open", we can write the initial version
    // of each file back to disk.  The directory at this point is completely
    // empty; but the bitmap has been changed to reflect the fact that
    // sectors on the disk have been allocated for the file headers and
    // to hold the file data for the directory and bitmap.

        DEBUG('f', "Writing bitmap and directory back to disk.\n");
	freeMap->WriteBack(freeMapFile);	 // flush changes to disk
	directory->WriteBack(directoryFile);

	if (DebugIsEnabled('f')) {
	    freeMap->Print();
	    directory->Print();

        delete freeMap; 
	delete directory; 
	delete mapHdr; 
	delete dirHdr;
	}
    } else {
    // if we are not formatting the disk, just open the files representing
    // the bitmap and directory; these are left open while Nachos is running
        freeMapFile = new OpenFile(FreeMapSector);
        directoryFile = new OpenFile(DirectorySector);
    }
}

// Split a path (origName) into the parent directory (return value, may be NULL)
// and the filename within the directory (fileName).
static OpenFile *getParentDirectory(const char *origName, OpenFile
        *rootDirFile, char **fileName, int *sector) {
    const char *delimiter = "/";
    char *name = strdup(origName);
    char *tok = strtok(name, delimiter);
    *fileName = (char*)origName;
    Directory *directory = new Directory(NumDirEntries);
    directory->FetchFrom(rootDirFile);
    OpenFile *dirFile = rootDirFile;
    *sector = DirectorySector;
    bool success = TRUE;
    while (tok != NULL) {
        char *nextTok = strtok(NULL, delimiter);
        if (nextTok == NULL) {
            *fileName = strdup(tok);
            break;
        }
        *sector = directory->Find(tok);
        if (*sector < 0) {
            success = FALSE;
            break;
        }
        FileHeader *hdr = new FileHeader();
        hdr->FetchFrom(*sector);
        if (!hdr->isDirectory) {
            if (nextTok != NULL) {
                success = FALSE;
                delete hdr;
                break;
            }
        }
        if (dirFile != rootDirFile) {
            delete dirFile;
        }
        dirFile = new OpenFile(*sector);
        directory = new Directory(NumDirEntries);
        directory->FetchFrom(dirFile);
        delete hdr;
        tok = nextTok;
    }
    if (!success) {
        delete directory;
        dirFile = NULL;
    }
    free(name);
    return dirFile;
}

bool
FileSystem::CreateFileOrDirectory(const char *name, int initialSize, bool isDirectory)
{
    Directory *directory;
    BitMap *freeMap;
    FileHeader *hdr;
    int sector;
    bool success;

    lock->P();
    directory = new Directory(NumDirEntries);
    char *fileName;
    int parentDirSector;
    OpenFile *parentDirFile = getParentDirectory(name, directoryFile, &fileName, &parentDirSector);
    if (parentDirFile == NULL) {
        lock->V();
        return FALSE;
    }
    directory->FetchFrom(parentDirFile);

    if (directory->Find(fileName) != -1)
      success = FALSE;			// file is already in directory
    else {	
        freeMap = new BitMap(NumSectors);
        freeMap->FetchFrom(freeMapFile);
        sector = freeMap->Find();	// find a sector to hold the file header
    	if (sector == -1) 		
            success = FALSE;		// no free block for file header 
        else if (!directory->Add(fileName, sector))
            success = FALSE;	// no space in directory
	else {
    	    hdr = new FileHeader();
            hdr->isDirectory = isDirectory;
	    if (!hdr->Allocate(freeMap, initialSize))
            	success = FALSE;	// no space on disk for data
	    else {	
	    	success = TRUE;
		// everthing worked, flush all changes back to disk
    	    	hdr->WriteBack(sector); 		
                if (isDirectory) {
                    OpenFile *dirFile = new OpenFile(sector);
                    Directory *dir = new Directory(NumDirEntries);
                    dir->Add(".", sector);
                    dir->Add("..", parentDirSector);
                    dir->WriteBack(dirFile);
                    delete dirFile;
                    delete dir;
                }
    	    	hdr->WriteBack(sector); 		
    	    	directory->WriteBack(parentDirFile);
    	    	freeMap->WriteBack(freeMapFile);
	    }
            delete hdr;
	}
        delete freeMap;
    }
    delete directory;
    lock->V();
    return success;
}

//----------------------------------------------------------------------
// FileSystem::Create
// 	Create a file in the Nachos file system (similar to UNIX create).
//	Since we can't increase the size of files dynamically, we have
//	to give Create the initial size of the file.
//
//	The steps to create a file are:
//	  Make sure the file doesn't already exist
//        Allocate a sector for the file header
// 	  Allocate space on disk for the data blocks for the file
//	  Add the name to the directory
//	  Store the new file header on disk 
//	  Flush the changes to the bitmap and the directory back to disk
//
//	Return TRUE if everything goes ok, otherwise, return FALSE.
//
// 	Create fails if:
//   		file is already in directory
//	 	no free space for file header
//	 	no free entry for file in directory
//	 	no free space for data blocks for the file 
//
// 	Note that this implementation assumes there is no concurrent access
//	to the file system!
//
//	"name" -- name of file to be created
//	"initialSize" -- size of file to be created
//----------------------------------------------------------------------

bool
FileSystem::Create(const char *name) {
    DEBUG('f', "Creating file %s, size 0\n", name);
    return CreateFileOrDirectory(name, 0, false);
}

bool
FileSystem::CreateDirectory(const char *name) {
    DEBUG('f', "Creating directory %s\n", name);
    return CreateFileOrDirectory(name, DirectoryFileSize, true);
}

//----------------------------------------------------------------------
// FileSystem::Open
// 	Open a file for reading and writing.  
//	To open a file:
//	  Find the location of the file's header, using the directory 
//	  Bring the header into memory
//
//	"name" -- the text name of the file to be opened
//----------------------------------------------------------------------

// If a file with header sector "sector" is open, return its index in the table,
// otherwise -1.
int FileSystem::SearchOpenFileWithSector(int sector) {
    lock->P();
    for (int i = 0; i < MAX_SYSTEM_OPEN_FILES; i++) {
        if (openFiles[i] && openFiles[i]->headerSector == sector) {
            lock->V();
            return i;
        }
    }
    lock->V();
    return -1;
}

int FileSystem::AddOpenFile(OpenFile *file) {
    lock->P();
    for (int i = 0; i < MAX_SYSTEM_OPEN_FILES; i++) {
        if (!openFiles[i]) {
            openFiles[i] = file;
            lock->V();
            return i;
        }
    }
    lock->V();
    return -1;
}

OpenFile *FileSystem::Open(const char *name)
{ 
    Directory *directory = new Directory(NumDirEntries);
    char *fileName;
    int parentDirSector;
    OpenFile *parentDirFile = getParentDirectory(name, directoryFile, &fileName, &parentDirSector);
    if (parentDirFile == NULL) {
        return NULL;
    }
    directory->FetchFrom(parentDirFile);
    OpenFile *openFile = NULL;

    DEBUG('f', "Opening file %s\n", name);
    int sector = directory->Find(fileName); 
    if (sector >= 0) {
        int index = SearchOpenFileWithSector(sector);
        if (index >= 0) {
            DEBUG('f', "Recovering open file (header sector %d) from system table\n", sector);
            openFile = openFiles[index];
            lock->P();
            refcounts[index]++;
            lock->V();
        } else {
            FileHeader *hdr = new FileHeader();
            hdr->FetchFrom(sector);
            if (!hdr->isDirectory) {
                // Name was found in directory and is a file
                DEBUG('f', "New open file (header sector %d) added to system table\n", sector);
	            openFile = new OpenFile(sector);
                index = AddOpenFile(openFile);
                if (index < 0) {
                    openFile = NULL;
                } else {
                    lock->P();
                    refcounts[index]++;
                    lock->V();
                }
            }
            delete hdr;
        }
    }
    delete directory;
    return openFile;				// return NULL if not found
}

void FileSystem::Close(OpenFile *file) {
    int index = SearchOpenFileWithSector(file->headerSector);
    ASSERT(index >= 0);
    lock->P();
    refcounts[index]--;
    if (refcounts[index] <= 0) {
        DEBUG('f', "Refcount of open file index %d reached 0, deleting\n", index);
        delete openFiles[index];
        openFiles[index] = NULL;
    }
    lock->V();
}


//----------------------------------------------------------------------
// FileSystem::Remove
// 	Delete a file from the file system.  This requires:
//	    Remove it from the directory
//	    Delete the space for its header
//	    Delete the space for its data blocks
//	    Write changes to directory, bitmap back to disk
//
//	Return TRUE if the file was deleted, FALSE if the file wasn't
//	in the file system.
//
//	"name" -- the text name of the file to be removed
//----------------------------------------------------------------------

bool FileSystem::Remove(const char *name)
{ 
    Directory *directory;
    BitMap *freeMap;
    FileHeader *fileHdr;
    int sector;
    
    lock->P();
    directory = new Directory(NumDirEntries);
    char *fileName;
    int parentDirSector;
    OpenFile *parentDirFile = getParentDirectory(name, directoryFile, &fileName, &parentDirSector);
    if (parentDirFile == NULL) {
        lock->V();
        return FALSE;
    }
    directory->FetchFrom(parentDirFile);

    sector = directory->Find(fileName);
    if (sector == -1) {
       delete directory;
        lock->V();
       return FALSE;			 // file not found 
    }

    lock->V();
    if (SearchOpenFileWithSector(sector) >= 0) {
        // File is open, we cannot remove it.
        DEBUG('f', "Attempted to remove open file (header sector %d)\n", sector);
        return FALSE;
    }

    fileHdr = new FileHeader();
    fileHdr->FetchFrom(sector);

    if (fileHdr->isDirectory) {
        OpenFile *dirFile = new OpenFile(sector);
        Directory *dir = new Directory(NumDirEntries);
        dir->FetchFrom(dirFile);
        if (!dir->IsEmpty()) {
        lock->V();
            return FALSE;
        }
        delete dirFile;
        delete dir;
    }

    freeMap = new BitMap(NumSectors);
    freeMap->FetchFrom(freeMapFile);

    fileHdr->Deallocate(freeMap);  		// remove data blocks
    freeMap->Clear(sector);			// remove header block
    directory->Remove(fileName);

    freeMap->WriteBack(freeMapFile);		// flush to disk
    directory->WriteBack(parentDirFile);        // flush to disk
    delete fileHdr;
    delete directory;
    delete freeMap;
        lock->V();
    return TRUE;
} 

int FileSystem::WriteToFile(OpenFile *file, const char *into, int numBytes) {
    file->lock->P();
    BitMap *freeMap = new BitMap(NumSectors);
    freeMap->FetchFrom(freeMapFile);
    if (file->seekPosition + numBytes > file->hdr->FileLength() &&
        !file->hdr->Allocate(freeMap, file->seekPosition + numBytes)) { 
        return 0;
    }
    freeMap->WriteBack(freeMapFile);
    int result = file->WriteAt(into, numBytes, file->seekPosition);
    file->seekPosition += result;
    file->lock->V();
    return result;
}

//----------------------------------------------------------------------
// FileSystem::List
// 	List all the files in the file system directory.
//----------------------------------------------------------------------

void FileSystem::List()
{
    Directory *directory = new Directory(NumDirEntries);

    directory->FetchFrom(directoryFile);
    directory->List();
    delete directory;
}

bool FileSystem::DoesFileExist(const char *name, bool *isDirectory) {
    Directory *directory = new Directory(NumDirEntries);
    char *fileName;
    int parentDirSector;
    OpenFile *parentDirFile = getParentDirectory(name, directoryFile, &fileName, &parentDirSector);
    if (parentDirFile == NULL) {
        return FALSE;
    }
    directory->FetchFrom(parentDirFile);
    int sector = directory->Find(fileName);
    if (sector < 0) {
        return FALSE;
    }
    FileHeader *hdr = new FileHeader;
    hdr->FetchFrom(sector);
    *isDirectory = hdr->isDirectory;
    return TRUE;
}

//----------------------------------------------------------------------
// FileSystem::Print
// 	Print everything about the file system:
//	  the contents of the bitmap
//	  the contents of the directory
//	  for each file in the directory,
//	      the contents of the file header
//	      the data in the file
//----------------------------------------------------------------------

void FileSystem::Print()
{
    FileHeader *bitHdr = new FileHeader();
    FileHeader *dirHdr = new FileHeader();
    BitMap *freeMap = new BitMap(NumSectors);
    Directory *directory = new Directory(NumDirEntries);

    printf("Bit map file header:\n");
    bitHdr->FetchFrom(FreeMapSector);
    bitHdr->Print();

    printf("Directory file header:\n");
    dirHdr->FetchFrom(DirectorySector);
    dirHdr->Print();

    freeMap->FetchFrom(freeMapFile);
    freeMap->Print();

    directory->FetchFrom(directoryFile);
    directory->Print();

    delete bitHdr;
    delete dirHdr;
    delete freeMap;
    delete directory;
} 
