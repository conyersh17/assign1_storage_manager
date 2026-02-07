// test_errors.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "storage_mgr.h"
#include "dberror.h"

void printTestResult(const char *testDesc, RC rc, RC expected) {
    if (rc != expected) {
        printf("FAIL: %s\n", testDesc);
        printf("  Error: %s\n", RC_message ? RC_message : "Unknown error");
    } else {
        if (rc != RC_OK)
            printf("PASS: %s\n  Error: %s\n", testDesc, RC_message ? RC_message : "Unknown error");
        else
            printf("PASS: %s\n", testDesc);
    }
}

void testOpenNonExistingFile(void) {
    SM_FileHandle fh;
    const char *desc = "Open non-existing file";

    RC rc = openPageFile("nonexistent_file.bin", &fh);
    printTestResult(desc, rc, RC_FILE_NOT_FOUND);
}

void testReadNonExistingPage(void) {
    SM_FileHandle fh;
    SM_PageHandle ph = malloc(PAGE_SIZE);
    const char *desc = "Read beyond last page";

    createPageFile("testfile.bin");
    openPageFile("testfile.bin", &fh);

    RC rc = readBlock(10, &fh, ph);
    printTestResult(desc, rc, RC_READ_NON_EXISTING_PAGE);

    closePageFile(&fh);
    destroyPageFile("testfile.bin");
    free(ph);
}

void testWriteNonExistingPage(void) {
    SM_FileHandle fh;
    SM_PageHandle ph = malloc(PAGE_SIZE);
    const char *desc = "Write beyond last page";

    createPageFile("testfile.bin");
    openPageFile("testfile.bin", &fh);
    memset(ph, 'a', PAGE_SIZE);

    RC rc = writeBlock(5, &fh, ph);
    printTestResult(desc, rc, RC_WRITE_FAILED);

    closePageFile(&fh);
    destroyPageFile("testfile.bin");
    free(ph);
}

void testCloseUninitializedFile(void) {
    SM_FileHandle fh;
    const char *desc = "Close uninitialized file handle";

    RC rc = closePageFile(&fh);
    printTestResult(desc, rc, RC_FILE_HANDLE_NOT_INIT);
}

int main(void) {
    initStorageManager();

    testOpenNonExistingFile();
    testReadNonExistingPage();
    testWriteNonExistingPage();
    testCloseUninitializedFile();

    return 0;
}
