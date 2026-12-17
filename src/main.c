#include <stdio.h>
#include <windows.h>

#define BUFFER_SIZE 4096

HANDLE getFile(char* fileName);
int processFile(HANDLE hFile);

int main(int argc, char *argv[]) {
    int returnStatus = 0;

    // Process as stdin
    if (argc < 2) {
        HANDLE hStdInput = GetStdHandle(
            STD_INPUT_HANDLE
        );

        if(hStdInput == INVALID_HANDLE_VALUE || hStdInput == NULL) {
            fprintf(stderr, "[ERROR] Couldn't get the standard input handle\n");
            return 1;
        }

        return processFile(hStdInput);
    }

    // Process as each file listed as args
    for(int i = 1; i < argc; i++) {
        char* fileName = argv[i];

        HANDLE hFile = getFile(fileName);

        if(hFile == INVALID_HANDLE_VALUE || hFile == NULL) {
            DWORD error = GetLastError();

            if(error == ERROR_FILE_NOT_FOUND) {
                fprintf(stderr, "[ERROR] File %s not found\n", fileName);
            }

            returnStatus = 1;
            continue;
        }

        int result = processFile(hFile);
        if (result != 0) {
            returnStatus = 1;
        }
        
        CloseHandle(hFile);
    }

    return returnStatus;
}

HANDLE getFile(char* fileName) {
    HANDLE hFile = CreateFileA(
        fileName,
        GENERIC_READ,
        FILE_SHARE_READ,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    return hFile;
}

int processFile(HANDLE hFile) {
    char buffer[BUFFER_SIZE];
    DWORD bytesRead, bytesWritten;
    HANDLE hStdOutput = GetStdHandle(
        STD_OUTPUT_HANDLE
    );

    if(hStdOutput == INVALID_HANDLE_VALUE || hStdOutput == NULL) {
        fprintf(stderr, "[ERROR] Couldn't get standard output handle\n");
        return 1;
    }

    // Read-Write stream: While there's content from the file to read, load to buffer and print to stdout.
    while (1) {
        BOOL isFileRead = ReadFile(
            hFile,
            buffer,
            sizeof(buffer),
            &bytesRead,
            NULL
        );

        if(!isFileRead) {
            DWORD error = GetLastError();

            // Note: When using stdin with a pipe, it might return this status when there's not more bytes to read from it. It's not an actual error, so we return 0.
            if(error == ERROR_BROKEN_PIPE) {
                return 0;
            }

            if(error == ERROR_INVALID_USER_BUFFER || error == ERROR_NOT_ENOUGH_MEMORY) {
                fprintf(stderr, "[ERROR] Not enough memory\n");
            }

            return 1;
        }

        BOOL isWriteFile = WriteFile(
            hStdOutput,
            buffer,
            bytesRead,
            &bytesWritten,
            NULL
        );

        if(!isWriteFile) {
            fprintf(stderr, "[ERROR] Couldn't write file output.");
            return 1;
        }

        // If there are not more bytes left to read
        if (bytesRead == 0) {
            break;
        }
    }

    return 0;
}