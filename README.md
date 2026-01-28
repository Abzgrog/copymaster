# Copymaster - Advanced File Copy Utility

[![C](https://img.shields.io/badge/language-C-blue.svg)](https://en.wikipedia.org/wiki/C_(programming_language))
[![License](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)

Copymaster is a powerful command-line utility for copying files with extended capabilities. Written in C, this tool provides numerous options for controlling the copy process, including permissions management, file positioning, and various copy modes.

## Table of Contents

- [Features](#features)
- [Building](#building)
- [Usage](#usage)
- [Options](#options)
- [Examples](#examples)
- [Error Handling](#error-handling)
- [Architecture](#architecture)
- [Project Evaluation](#project-evaluation)

## Features

- Fast and slow copy modes with configurable buffer sizes
- Multiple file creation modes (create, overwrite, append)
- Advanced file positioning and partial copying
- Permission management (chmod, umask)
- Hard link creation
- Sparse file support
- Inode-based file selection
- File truncation and deletion
- Comprehensive error handling with detailed exit codes

## Building

To build the project, simply use the provided Makefile:

```bash
make
```

To clean build artifacts:

```bash
make clean
```

## Usage

```bash
./copymaster [OPTIONS] SOURCE DEST
```

## Options

### Basic Copy Modes

- `-f, --fast` - Fast copying using maximum buffer size (16MB)
- `-s, --slow` - Slow copying using 1-byte buffer

### Output File Creation Modes

- `-c MODE, --create=MODE` - Create file with permissions MODE (octal format). Fails if file exists.
- `-o, --overwrite` - Overwrite existing file
- `-a, --append` - Append data to existing file
- `-K, --link` - Create hard link instead of copying

### Positioning and Partial Copying

- `-l X,POS1,POS2,NUM, --lseek=X,POS1,POS2,NUM` - Copy using positioning:
  - `X` - positioning type for output: `b` (beginning), `e` (end), `c` (current)
  - `POS1` - position in input file (negative values count from end)
  - `POS2` - position in output file
  - `NUM` - number of bytes to copy

### Permission Management

- `-m MODE, --chmod=MODE` - Set permissions MODE for output file (octal format)
- `-u UTR,UTR,..., --umask=UTR,UTR,...` - Modify umask before copying:
  - UTR format: user (u/g/o) + operation (+/-) + permission (r/w/x)
  - Example: `u+r,g-w,o+x` (add read for owner, remove write for group, add execute for others)

### File Operations

- `-i INODE, --inode=INODE` - Copy only if input file has specified inode
- `-t SIZE, --truncate=SIZE` - Truncate input file to SIZE bytes after copying
- `-d, --delete` - Delete input file after successful copy
- `-S, --sparse` - Create sparse file
- `-D, --directory` - Directory mode operation

## Examples

1. Fast file copy:
```bash
./copymaster --fast source.txt destination.txt
```

2. Copy with specific permissions:
```bash
./copymaster --create 0644 source.txt destination.txt
```

3. Partial copy with positioning:
```bash
./copymaster --lseek b,100,50,1000 source.txt destination.txt
```
(Copy 1000 bytes starting at offset 100 from input file, writing at offset 50 in output file)

4. Copy with permission change:
```bash
./copymaster --chmod 0755 source.txt destination.txt
```

5. Copy with umask modification:
```bash
./copymaster --umask u+r,g-w,o+x source.txt destination.txt
```

6. Create hard link:
```bash
./copymaster --link source.txt destination.txt
```

## Error Handling

The program uses detailed error codes for different situations:
- Code 21: General I/O errors
- Code 22: Append mode errors
- Code 23: File creation errors
- Code 24: Overwrite mode errors
- Code 26: File deletion errors
- Code 27: Inode check errors
- Code 30: Hard link creation errors
- Code 31: File truncation errors
- Code 32: Umask setting errors
- Code 33: File positioning errors
- Code 34: Permission change errors
- Code 42: Parameter conflicts

## Architecture

The project consists of two main modules:

1. **copymaster** (`copymaster.c`) - Main module containing `main()` function and copy logic implementation
2. **options** (`options.c`, `options.h`) - Module for command-line parameter processing

The `CopymasterOptions` structure contains all program settings, and the `ParseCopymasterOptions()` function handles command-line argument parsing.

## Project Evaluation

### Complexity: Medium/High

This project demonstrates advanced C programming and systems programming skills:

**Strengths:**
- Comprehensive command-line parameter processing using getopt_long
- Low-level system calls (open, read, write, lseek, chmod, unlink)
- File descriptor and permission management
- Detailed error handling with specific exit codes
- Modular architecture with clear separation of concerns
- Various copy modes and performance optimization

**Technical Features:**
- Buffering for I/O optimization
- Multiple file positioning modes
- Parameter conflict validation
- Umask and file permissions handling

### Portfolio Value: Excellent

This project is highly suitable for a portfolio because:

1. **Systems Programming Demonstration** - Shows deep understanding of Linux/Unix filesystem operations
2. **Complexity** - Implementation of numerous options and their interactions requires advanced skills
3. **Practical Applicability** - The utility solves real problems and can be useful in daily work
4. **Code Quality** - Clear structure, error handling, and modularity indicate high-level development skills
5. **Implementation Completeness** - The project covers multiple aspects of file operations, making it a comprehensive solution

The project demonstrates not only technical skills but also the ability to design complex systems with multiple interrelated components, which is highly valued in systems software development.

## Contributing

Contributions are welcome! Please feel free to submit a Pull Request.

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.
