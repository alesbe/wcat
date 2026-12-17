#include <stdio.h>
#include <windows.h>

// open()	CreateFileA()
// read()	ReadFile()
// write()	WriteFile()
// close()	CloseHandle()
// File descriptor (int)	HANDLE
// errno	GetLastError()
// STDOUT_FILENO	GetStdHandle(STD_OUTPUT_HANDLE)
// malloc()	malloc() o HeapAlloc()

#define INITIAL_BUFFER_SIZE 4096

void readFile(char* fileName);

int main(int argc, char *argv[]) {
    // Validate usage
    if (argc < 2) {
        printf("Usage: wcat [file]\n");
        return 1;
    }

    readFile(argv[1]);

    return 0;
}

void readFile(char* fileName) {
    HANDLE hFile = CreateFileA(
        fileName,
        GENERIC_READ,
        FILE_SHARE_READ,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if(hFile == INVALID_HANDLE_VALUE) {
        DWORD error = GetLastError();

        if(error == ERROR_FILE_NOT_FOUND) {
            printf("[ERROR] File %s not found\n", fileName);
        }

        return;
    }

    char buffer[INITIAL_BUFFER_SIZE];
    DWORD bytesRead;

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

            if(error == ERROR_INVALID_USER_BUFFER || error == ERROR_NOT_ENOUGH_MEMORY) {
                printf("[ERROR] Not enough memory\n");
            }

            break;
        } else {
            for(DWORD i = 0; i < bytesRead; i++) {
                printf("%c", buffer[i]);
            }
        }

        if (bytesRead == 0) {
            break;
        }
    }

    CloseHandle(hFile);

    return;
}