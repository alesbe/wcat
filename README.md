# wcat: Lightweight cat-like command for Windows

`wcat` is a minimal implementation of the Unix `cat` utility for Windows, written in C using the native Win32 API. It concatenates files and copies their contents to standard output (`stdout`) without requiring WSL or third-party libraries.

<img width="1478" height="426" alt="image" src="https://github.com/user-attachments/assets/33b3f4a5-abe7-4627-b675-20027e5bf9f3" />

## Features

- Read and concatenate multiple files in order.
- Read from standard input (`stdin`) when no file arguments are provided.
- Support pipes and output redirection through the shell.
- Number output lines continuously across multiple files.
- Process data in 4 KiB blocks without loading entire files into memory.
- Continue processing remaining files after an input error.

## Build

Requires GCC (MinGW-w64) and GNU Make.

```powershell
mingw32-make
```

Alternatively, compile directly:

```powershell
gcc -Wall -Wextra -O2 src/main.c -o wcat.exe
```

## Usage

```text
wcat [options] [file ...]
```

### Options

| Option | Description |
|--------|-------------|
| `-n` | Number all output lines. |

### Display a file

```powershell
.\wcat.exe file.txt
```

### Concatenate multiple files

```powershell
.\wcat.exe file1.txt file2.txt
```

### Number output lines

```powershell
.\wcat.exe -n file1.txt file2.txt
```

### Read from standard input

```powershell
echo Hello | .\wcat.exe
```

### Redirect output to a file

```cmd
wcat.exe file1.txt file2.txt > combined.txt
```

## Exit codes

| Code | Description |
|------|-------------|
| `0` | Successful execution. |
| `1` | An error occurred during execution. |
