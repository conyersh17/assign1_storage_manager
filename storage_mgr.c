#include "storage_mgr.h"
#include "dberror.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define METADATA_SIZE sizeof(int)

static RC saveTotalPagesToFile(FILE *fp, int totalPages) {
    if (fseek(fp, 0, SEEK_SET) != 0)
        THROW(RC_WRITE_FAILED, "Failed to seek to beginning of file to save total pages");
    if (fwrite(&totalPages, sizeof(int), 1, fp) != 1)
        THROW(RC_WRITE_FAILED, "Failed to write total pages to file");
    fflush(fp);
    return RC_OK;
}

static RC loadTotalPagesFromFile(FILE *fp, int *totalPages) {
    if (fseek(fp, 0, SEEK_SET) != 0)
        THROW(RC_WRITE_FAILED, "Failed to seek to beginning of file to load total pages");
    if (fread(totalPages, sizeof(int), 1, fp) != 1)
        THROW(RC_WRITE_FAILED, "Failed to read total pages from file");
    return RC_OK;
}

void initStorageManager(void) {
    // No initialization needed for this simple storage manager
}

RC createPageFile(char *fileName) {
    FILE *fp = fopen(fileName, "wb");
    if (fp == NULL)
        THROW(RC_WRITE_FAILED, "Could not create file");

    int totalPages = 1;
    if (fwrite(&totalPages, sizeof(int), 1, fp) != 1) {
        fclose(fp);
        THROW(RC_WRITE_FAILED, "Failed to write total pages metadata");
    }

    char *emptyPage = calloc(PAGE_SIZE, sizeof(char));
    if (emptyPage == NULL) {
        fclose(fp);
        THROW(RC_WRITE_FAILED, "Memory allocation failed");
    }

    size_t written = fwrite(emptyPage, sizeof(char), PAGE_SIZE, fp);
    free(emptyPage);
    fclose(fp);

    if (written != PAGE_SIZE)
        THROW(RC_WRITE_FAILED, "Failed to write initial empty page");

    return RC_OK;
}

RC openPageFile(char *fileName, SM_FileHandle *fHandle) {
    if (fHandle == NULL)
        THROW(RC_FILE_HANDLE_NOT_INIT, "File handle pointer is NULL");

    FILE *fp = fopen(fileName, "rb+");
    if (fp == NULL)
        THROW(RC_FILE_NOT_FOUND, "File not found");

    int totalPages;
    RC rc = loadTotalPagesFromFile(fp, &totalPages);
    if (rc != RC_OK) {
        fclose(fp);
        THROW(rc, "Failed to load total pages from file");
    }

    fHandle->fileName = fileName;
    fHandle->totalNumPages = totalPages;
    fHandle->curPagePos = 0;
    fHandle->mgmtInfo = fp;

    return RC_OK;
}

RC closePageFile(SM_FileHandle *fHandle) {
    if (fHandle == NULL || fHandle->mgmtInfo == NULL)
        THROW(RC_FILE_HANDLE_NOT_INIT, "File handle is not initialized");

    FILE *fp = (FILE *)fHandle->mgmtInfo;
    if (fclose(fp) != 0)
        THROW(RC_WRITE_FAILED, "Failed to close file");

    fHandle->mgmtInfo = NULL;
    return RC_OK;
}

RC destroyPageFile(char *fileName) {
    if (remove(fileName) != 0)
        THROW(RC_FILE_NOT_FOUND, "File not found to delete");
    return RC_OK;
}

RC readBlock(int pageNum, SM_FileHandle *fHandle, SM_PageHandle memPage) {
    if (fHandle == NULL || fHandle->mgmtInfo == NULL)
        THROW(RC_FILE_HANDLE_NOT_INIT, "File handle is not initialized");

    if (pageNum < 0 || pageNum >= fHandle->totalNumPages)
        THROW(RC_READ_NON_EXISTING_PAGE, "Attempted to read a non-existing page");

    FILE *fp = (FILE *)fHandle->mgmtInfo;
    long offset = METADATA_SIZE + (long)pageNum * PAGE_SIZE;

    if (fseek(fp, offset, SEEK_SET) != 0)
        THROW(RC_WRITE_FAILED, "Seek failed in file");

    size_t bytesRead = fread(memPage, sizeof(char), PAGE_SIZE, fp);
    if (bytesRead != PAGE_SIZE)
        THROW(RC_WRITE_FAILED, "Failed to read full page");

    fHandle->curPagePos = pageNum;
    return RC_OK;
}

int getBlockPos(SM_FileHandle *fHandle) {
    if (fHandle == NULL)
        return -1;
    return fHandle->curPagePos;
}

RC readFirstBlock(SM_FileHandle *fHandle, SM_PageHandle memPage) {
    return readBlock(0, fHandle, memPage);
}

RC readPreviousBlock(SM_FileHandle *fHandle, SM_PageHandle memPage) {
    if (fHandle == NULL)
        THROW(RC_FILE_HANDLE_NOT_INIT, "File handle is not initialized");

    int prevPage = fHandle->curPagePos - 1;
    if (prevPage < 0)
        THROW(RC_READ_NON_EXISTING_PAGE, "Attempted to read a page before first page");

    return readBlock(prevPage, fHandle, memPage);
}

RC readCurrentBlock(SM_FileHandle *fHandle, SM_PageHandle memPage) {
    if (fHandle == NULL)
        THROW(RC_FILE_HANDLE_NOT_INIT, "File handle is not initialized");

    return readBlock(fHandle->curPagePos, fHandle, memPage);
}

RC readNextBlock(SM_FileHandle *fHandle, SM_PageHandle memPage) {
    if (fHandle == NULL)
        THROW(RC_FILE_HANDLE_NOT_INIT, "File handle is not initialized");

    int nextPage = fHandle->curPagePos + 1;
    if (nextPage >= fHandle->totalNumPages)
        THROW(RC_READ_NON_EXISTING_PAGE, "Attempted to read a page after last page");

    return readBlock(nextPage, fHandle, memPage);
}

RC readLastBlock(SM_FileHandle *fHandle, SM_PageHandle memPage) {
    if (fHandle == NULL)
        THROW(RC_FILE_HANDLE_NOT_INIT, "File handle is not initialized");

    return readBlock(fHandle->totalNumPages - 1, fHandle, memPage);
}

RC writeBlock(int pageNum, SM_FileHandle *fHandle, SM_PageHandle memPage) {
    if (fHandle == NULL || fHandle->mgmtInfo == NULL)
        THROW(RC_FILE_HANDLE_NOT_INIT, "File handle is not initialized");

    if (pageNum < 0 || pageNum >= fHandle->totalNumPages)
        THROW(RC_WRITE_FAILED, "Attempted to write to a non-existing page");

    FILE *fp = (FILE *)fHandle->mgmtInfo;
    long offset = METADATA_SIZE + (long)pageNum * PAGE_SIZE;

    if (fseek(fp, offset, SEEK_SET) != 0)
        THROW(RC_WRITE_FAILED, "Seek failed in file");

    size_t written = fwrite(memPage, sizeof(char), PAGE_SIZE, fp);
    fflush(fp);

    if (written != PAGE_SIZE)
        THROW(RC_WRITE_FAILED, "Failed to write full page");

    fHandle->curPagePos = pageNum;
    return RC_OK;
}

RC writeCurrentBlock(SM_FileHandle *fHandle, SM_PageHandle memPage) {
    if (fHandle == NULL)
        THROW(RC_FILE_HANDLE_NOT_INIT, "File handle is not initialized");

    return writeBlock(fHandle->curPagePos, fHandle, memPage);
}

RC appendEmptyBlock(SM_FileHandle *fHandle) {
    if (fHandle == NULL || fHandle->mgmtInfo == NULL)
        THROW(RC_FILE_HANDLE_NOT_INIT, "File handle is not initialized");

    FILE *fp = (FILE *)fHandle->mgmtInfo;

    if (fseek(fp, 0, SEEK_END) != 0)
        THROW(RC_WRITE_FAILED, "Failed to seek to end of file");

    char *emptyPage = calloc(PAGE_SIZE, sizeof(char));
    if (emptyPage == NULL)
        THROW(RC_WRITE_FAILED, "Memory allocation failed");

    size_t written = fwrite(emptyPage, sizeof(char), PAGE_SIZE, fp);
    free(emptyPage);

    if (written != PAGE_SIZE)
        THROW(RC_WRITE_FAILED, "Failed to write empty page");

    fHandle->totalNumPages++;

    RC rc = saveTotalPagesToFile(fp, fHandle->totalNumPages);
    if (rc != RC_OK)
        return rc;

    fflush(fp);
    return RC_OK;
}

RC ensureCapacity(int numberOfPages, SM_FileHandle *fHandle) {
    if (fHandle == NULL || fHandle->mgmtInfo == NULL)
        THROW(RC_FILE_HANDLE_NOT_INIT, "File handle is not initialized");

    while (fHandle->totalNumPages < numberOfPages) {
        RC rc = appendEmptyBlock(fHandle);
        if (rc != RC_OK)
            return rc;
    }
    return RC_OK;
}
