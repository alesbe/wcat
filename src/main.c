#include <stdio.h>
#include <windows.h>

#define BUFFER_SIZE 4096

// Arguments
typedef struct
{
    bool numberLines;
} Options;

int parseArguments(char* argument, char** files, int* fileCount, Options* options);
int copyStream(HANDLE hFile, HANDLE hOutput, const Options* options);
int processFile(char* fileName, HANDLE hOutput, const Options* options);
int processStdin(HANDLE hOutput, const Options* options);
int writeNumberedLines(HANDLE hOutput, char* buffer, int bytesRead, DWORD* bytesWritten, int* lineNumber);
int printCount(int* lineNumber, HANDLE hOutput, DWORD* bytesWritten);

int main(int argc, char *argv[]) {
    Options options = {0};
    int returnStatus = 0;

    char* files[argc];
    int fileCount = 0;

    // Load option flags
    for(int i = 1; i < argc; i++) {
        if(parseArguments(argv[i], files, &fileCount, &options) != 0) {
            returnStatus = 1;
        }
    }

    // Get stdout handle
    HANDLE hStdOutput = GetStdHandle(
        STD_OUTPUT_HANDLE
    );

    if(hStdOutput == INVALID_HANDLE_VALUE || hStdOutput == NULL) {
        fprintf(stderr, "[ERROR] Couldn't get standard output handle\n");
        return 1;
    }

    // Process as stdin
    if (fileCount == 0) {
        return processStdin(hStdOutput, &options);
    }

    // Process as each file listed as args
    for(int i = 0; i < fileCount; i++) {
        if(processFile(files[i], hStdOutput, &options) != 0) {
            returnStatus = 1;
        }
    }

    return returnStatus;
}

int parseArguments(char* argument, char** files, int* fileCount, Options* options) {
    // If it's a flag
    if(argument[0] == '-') {
        switch (argument[1])
        {
        case 'n':
            options->numberLines = true;
            break;
        
        default:
            break;
        }

        return 0;

    // If it's a file
    } else {
        files[*fileCount] = argument;
        (*fileCount)++;
        return 0;
    }
}

int processFile(char* fileName, HANDLE hOutput, const Options* options) {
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

    int result = copyStream(hFile, hOutput, options);

    CloseHandle(hFile);

    return result;
}

int processStdin(HANDLE hOutput, const Options* options) {
    // Get stdin handle
    HANDLE hStdInput = GetStdHandle(
        STD_INPUT_HANDLE
    );

    if(hStdInput == INVALID_HANDLE_VALUE || hStdInput == NULL) {
        fprintf(stderr, "[ERROR] Couldn't get the standard input handle\n");
        return 1;
    }

    return copyStream(hStdInput, hOutput, options);
}

int copyStream(HANDLE hInput, HANDLE hOutput, const Options* options) {
    char buffer[BUFFER_SIZE];
    DWORD bytesRead, bytesWritten;
    static int lineNumber = 1; // We define it as static because we wanna keep the same count while processing different files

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
        
        // If there are not more bytes left to read
        if (bytesRead == 0) {
            break;
        }

        // Check options
        if(options->numberLines) {
            writeNumberedLines(hOutput, buffer, bytesRead, &bytesWritten, &lineNumber);

        // If no options, write whole the buffer
        } else {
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
        }
    }

    return 0;
}

int writeNumberedLines(HANDLE hOutput, char* buffer, int bytesRead, DWORD* bytesWritten, int* lineNumber) {
    int initialPosition = 0;

    for(int i = 0; i < bytesRead; i++) {

        // If it's a new line or start of buffer
        if(buffer[i] == '\n') {
            if(printCount(lineNumber, hOutput, bytesWritten) == 1) {
                fprintf(stderr, "[ERROR] Couldn't write number prefix.");
                return 1;
            }

            BOOL isWriteFile = WriteFile(
                hOutput,
                buffer + initialPosition,
                i - initialPosition + 1,
                bytesWritten,
                NULL
            );

            if(!isWriteFile) {
                fprintf(stderr, "[ERROR] Couldn't write file output.");
                return 1;
            }

            initialPosition = i + 1;
            *lineNumber = *lineNumber + 1;
        }

        // If we got to the end of the bytes to write, print the rest
        if(i == bytesRead - 1) {
            if(printCount(lineNumber, hOutput, bytesWritten) == 1) {
                fprintf(stderr, "[ERROR] Couldn't write number prefix.");
                return 1;
            }

            BOOL isWriteFile = WriteFile(
                hOutput,
                buffer + initialPosition,
                i - initialPosition + 1,
                bytesWritten,
                NULL
            );

            if(!isWriteFile) {
                fprintf(stderr, "[ERROR] Couldn't write number prefix.");
                return 1;
            }

            // Write new line. If there are multiple files, it doesnt print it right under
            char newLine = '\n';
            isWriteFile = WriteFile(
                hOutput,
                &newLine,
                1,
                bytesWritten,
                NULL
            );

            if(!isWriteFile) {
                fprintf(stderr, "[ERROR] Couldn't write number prefix.");
                return 1;
            }
            *lineNumber = *lineNumber + 1;
        }
    }

    return 0;
}

int printCount(int* lineNumber, HANDLE hOutput, DWORD* bytesWritten) {
    char numPrefix[32];
    int prefixLength = snprintf(numPrefix, sizeof(numPrefix), "%6d\t", *lineNumber);

    BOOL isWriteFile = WriteFile(
        hOutput,
        numPrefix,
        prefixLength,
        bytesWritten,
        NULL
    );

    if(!isWriteFile) {
        fprintf(stderr, "[ERROR] Couldn't write number prefix.");
        return 1;
    }

    return 0;
}