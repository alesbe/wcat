#include <stdio.h>
#include <windows.h>

#define BUFFER_SIZE 4096

int copyStream(HANDLE hFile, HANDLE hOutput);
int processFile(char* fileName, HANDLE hOutput);
int processStdin(HANDLE hOutput);


int main(int argc, char *argv[]) {
    int returnStatus = 0;

    // Get stdout handle
    HANDLE hStdOutput = GetStdHandle(
        STD_OUTPUT_HANDLE
    );

    if(hStdOutput == INVALID_HANDLE_VALUE || hStdOutput == NULL) {
        fprintf(stderr, "[ERROR] Couldn't get standard output handle\n");
        return 1;
    }

    // Process as stdin
    if (argc < 2) {
        return processStdin(hStdOutput);
    }

    // Process as each file listed as args
    for(int i = 1; i < argc; i++) {
        if(processFile(argv[i], hStdOutput) != 0) {
            returnStatus = 1;
        }
    }

    return returnStatus;
}

int processFile(char* fileName, HANDLE hOutput) {
    HANDLE hFile = CreateFileA(
        fileName,
        GENERIC_READ,
        FILE_SHARE_READ,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if(hFile == INVALID_HANDLE_VALUE || hFile == NULL) {
        DWORD error = GetLastError();

        if(error == ERROR_FILE_NOT_FOUND) {
            fprintf(stderr, "[ERROR] File %s not found\n", fileName);
        }

        return 1;
    }

    int result = copyStream(hFile, hOutput);

    CloseHandle(hFile);

    return result;
}


int processStdin(HANDLE hOutput) {
    // Get stdin handle
    HANDLE hStdInput = GetStdHandle(
        STD_INPUT_HANDLE
    );

    if(hStdInput == INVALID_HANDLE_VALUE || hStdInput == NULL) {
        fprintf(stderr, "[ERROR] Couldn't get the standard input handle\n");
        return 1;
    }

    return copyStream(hStdInput, hOutput);
}

int copyStream(HANDLE hInput, HANDLE hOutput) {
    char buffer[BUFFER_SIZE];
    DWORD bytesRead, bytesWritten;

    // Read-Write stream: While there's content from the file to read, load to buffer and print to stdout.
    while (1) {
        BOOL isFileRead = ReadFile(
            hInput,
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
            hOutput,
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