// filehdr.cc 
//	Routines for managing the disk file header (in UNIX, this
//	would be called the i-node).
//
//	The file header is used to locate where on disk the 
//	file's data is stored.  We implement this as a fixed size
//	table of pointers -- each entry in the table points to the 
//	disk sector containing that portion of the file data
//	(in other words, there are no indirect or doubly indirect 
//	blocks). The table size is chosen so that the file header
//	will be just big enough to fit in one disk sector, 
//
//      Unlike in a real system, we do not keep track of file permissions, 
//	ownership, last modification date, etc., in the file header. 
//
//	A file header can be initialized in two ways:
//	   for a new file, by modifying the in-memory data structure
//	     to point to the newly allocated data blocks
//	   for a file already on disk, by reading the file header from disk
//
// Copyright (c) 1992-1993 The Regents of the University of California.
// All rights reserved.  See copyright.h for copyright notice and limitation 
// of liability and disclaimer of warranty provisions.

#include "copyright.h"

#include "system.h"
#include <algorithm>
#include "filehdr.h"

#define PointersPerSector (SectorSize / sizeof(int))
#define UnusedPointer 0

FileHeader::FileHeader() {
    numBytes = numSectors = 0;
    for (unsigned i = 0; i < NumDirect; i++) {
        dataSectors[i] = UnusedPointer;
    }
    for (int i = 0; i < NumIndirectLevels; i++) {
        indirectDataSectors[i] = UnusedPointer;
    }
}

unsigned FileHeader::MaximumFileSizeBytes() {
    unsigned sectors = NumDirect;
    unsigned dataSectorsInLevel = 1;
    for (int level = 0; level < NumIndirectLevels; level++) {
        dataSectorsInLevel *= PointersPerSector;
        sectors += dataSectorsInLevel;
    }
    return sectors * SectorSize;
}

//----------------------------------------------------------------------
// FileHeader::Allocate
// 	Initialize a fresh file header for a newly created file.
//	Allocate data blocks for the file out of the map of free disk blocks.
//	Return FALSE if there are not enough free blocks to accomodate
//	the new file.
//
//	"freeMap" is the bit map of free disk sectors
//	"fileSize" is the bit map of free disk sectors
//----------------------------------------------------------------------

static unsigned getSectorsNeededForFile(int fileSize) {
    unsigned numDataSectors = divRoundUp(fileSize, SectorSize);
    unsigned totalSectors = numDataSectors;
    if (numDataSectors <= NumDirect) {
        return totalSectors;
    }
    unsigned remainingSectors = numDataSectors - NumDirect;
    unsigned dataSectorsInLevel = 1;
    for (int level = 0; level < NumIndirectLevels && remainingSectors > 0; level++) {
        dataSectorsInLevel *= PointersPerSector;
        unsigned usedSectors = std::min(dataSectorsInLevel, remainingSectors);
        unsigned numPointers = 1;
        for (int l = 0; l <= level; l++) {
            numPointers *= PointersPerSector;
            unsigned numPointerSectors = divRoundUp(usedSectors, numPointers);
            totalSectors += numPointerSectors;
        }
        remainingSectors -= usedSectors;
    }
    return totalSectors;
}

static bool allocateIndirect(BitMap *freeMap, int level, unsigned *numSectors, int *destSector) {
    ASSERT(*numSectors > 0);
    int sectors[PointersPerSector] = { UnusedPointer };
    if (*destSector == UnusedPointer) {
        int indirectSector = freeMap->Find();
        if (indirectSector < 0) {
            return FALSE;
        }
        *destSector = indirectSector;
        synchDisk->WriteSector(*destSector, (char *)sectors);
    } else {
        synchDisk->ReadSector(*destSector, (char *)sectors);
    }
    for (unsigned i = 0; i < PointersPerSector && *numSectors > 0; i++) {
        if (level > 0) {
            bool success = allocateIndirect(freeMap, level - 1, numSectors, &sectors[i]);
            if (!success) {
                return FALSE;
            }
        } else if (sectors[i] == UnusedPointer) {
            // level == 0
            int dataSector = freeMap->Find();
            if (dataSector < 0) {
                return FALSE;
            }
            sectors[i] = dataSector;
            (*numSectors)--;
        }
    }
    synchDisk->WriteSector(*destSector, (char *)sectors);
    return TRUE;
}

bool
FileHeader::Allocate(BitMap *freeMap, int newSize)
{
    if (newSize <= numBytes) {
        return true;
    }
    unsigned prevSize = numBytes;
    if ((unsigned)newSize > MaximumFileSizeBytes() ||
        (unsigned)freeMap->NumClear() <
            getSectorsNeededForFile(newSize) -
            getSectorsNeededForFile(prevSize)
        ) {
        return FALSE;
    }
    numBytes = newSize;
    int prevNumSectors = numSectors;
    numSectors = divRoundUp(newSize, SectorSize);
    if (numSectors <= prevNumSectors) {
        return TRUE;
    }
    unsigned remainingSectors = numSectors - prevNumSectors;
    for (unsigned i = 0; i < NumDirect && remainingSectors > 0; i++) {
        if (dataSectors[i] == UnusedPointer) {
            int dataSector = freeMap->Find();
            if (dataSector < 0) {
                return FALSE;
            }
            dataSectors[i] = dataSector;
            remainingSectors--;
        }
    }
    for (int level = 0; level < NumIndirectLevels && remainingSectors > 0; level++) {
        if (!allocateIndirect(freeMap, level, &remainingSectors, &indirectDataSectors[level])) {
            return FALSE;
        }
    }
    return remainingSectors == 0;
}

//----------------------------------------------------------------------
// FileHeader::Deallocate
// 	De-allocate all the space allocated for data blocks for this file.
//
//	"freeMap" is the bit map of free disk sectors
//----------------------------------------------------------------------

static void deallocateIndirect(BitMap *freeMap, int level, int destSector) {
    int sectors[PointersPerSector] = { UnusedPointer };
    synchDisk->ReadSector(destSector, (char *)sectors);
    for (unsigned i = 0; i < PointersPerSector; i++) {
        if (sectors[i] == UnusedPointer) {
            break;
        }
        ASSERT(freeMap->Test(sectors[i]));
        if (level > 0) {
            deallocateIndirect(freeMap, level - 1, sectors[i]);
        } else {
            freeMap->Clear(sectors[i]);
        }
    }
    freeMap->Clear(destSector);
}


void 
FileHeader::Deallocate(BitMap *freeMap)
{
    for (unsigned i = 0; i < NumDirect; i++) {
        if (dataSectors[i] != UnusedPointer) {
            ASSERT(freeMap->Test(dataSectors[i]));
            freeMap->Clear(dataSectors[i]);
        }
    }
    for (int level = 0; level < NumIndirectLevels; level++) {
        if (indirectDataSectors[level] == UnusedPointer) {
            break;
        }
        ASSERT(freeMap->Test(indirectDataSectors[level]));
        deallocateIndirect(freeMap, level, indirectDataSectors[level]);
    }
}

//----------------------------------------------------------------------
// FileHeader::FetchFrom
// 	Fetch contents of file header from disk. 
//
//	"sector" is the disk sector containing the file header
//----------------------------------------------------------------------

void
FileHeader::FetchFrom(int sector)
{
    synchDisk->ReadSector(sector, (char *)this);
}

//----------------------------------------------------------------------
// FileHeader::WriteBack
// 	Write the modified contents of the file header back to disk. 
//
//	"sector" is the disk sector to contain the file header
//----------------------------------------------------------------------

void
FileHeader::WriteBack(int sector)
{
    synchDisk->WriteSector(sector, (char *)this); 
}

//----------------------------------------------------------------------
// FileHeader::ByteToSector
// 	Return which disk sector is storing a particular byte within the file.
//      This is essentially a translation from a virtual address (the
//	offset in the file) to a physical address (the sector where the
//	data at the offset is stored).
//
//	"offset" is the location within the file of the byte in question
//----------------------------------------------------------------------

static int searchSectorIndexIndirect(int sector, int sectorIndex, int level) {
    int sectors[PointersPerSector];
    synchDisk->ReadSector(sector, (char *)sectors);
    if (level > 0) {
        int numSectorsInNextLevel = 1;
        for (int i = 0; i < level; i++) {
            numSectorsInNextLevel *= PointersPerSector;
        }
        int nextSector = sectors[sectorIndex / numSectorsInNextLevel];
        int nextSectorIndex = sectorIndex % numSectorsInNextLevel;
        return searchSectorIndexIndirect(nextSector, nextSectorIndex, level - 1);
    }
    return sectors[sectorIndex];
}

int
FileHeader::ByteToSector(int offset)
{
    if ((unsigned)offset / SectorSize < NumDirect) {
        return(dataSectors[offset / SectorSize]);
    }
    unsigned sectorIndex = offset / SectorSize - NumDirect;
    for (int level = 0; level < NumIndirectLevels; level++) {
        unsigned numSectorsInLevel = 1;
        for (int i = 0; i <= level; i++) {
            numSectorsInLevel *= PointersPerSector;
        }
        if (sectorIndex < numSectorsInLevel) {
            return searchSectorIndexIndirect(indirectDataSectors[level], sectorIndex, level);
        }
        sectorIndex -= numSectorsInLevel;
    }
    ASSERT(FALSE);
    return 0;
}

//----------------------------------------------------------------------
// FileHeader::FileLength
// 	Return the number of bytes in the file.
//----------------------------------------------------------------------

int
FileHeader::FileLength()
{
    return numBytes;
}

int
FileHeader::GetNumSectors()
{
    return numSectors;
}

//----------------------------------------------------------------------
// FileHeader::Print
// 	Print the contents of the file header, and the contents of all
//	the data blocks pointed to by the file header.
//----------------------------------------------------------------------

void
FileHeader::Print()
{
    int i, j, k;
    char *data = new char[SectorSize];

    printf("FileHeader contents.  File size: %d.  File blocks:\n", numBytes);
    for (i = 0; i < numSectors; i++)
	printf("%d ", dataSectors[i]);
    printf("\nFile contents:\n");
    for (i = k = 0; i < numSectors; i++) {
	synchDisk->ReadSector(dataSectors[i], data);
        for (j = 0; (j < SectorSize) && (k < numBytes); j++, k++) {
	    if ('\040' <= data[j] && data[j] <= '\176')   // isprint(data[j])
		printf("%c", data[j]);
            else
		printf("\\%x", (unsigned char)data[j]);
	}
        printf("\n"); 
    }
    delete [] data;
}
