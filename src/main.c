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

    int main(int argc, char *argv[]) {
        Options options = {0};
        int returnStatus = 0;

        char* files[argc];
        int fileCount = 0;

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