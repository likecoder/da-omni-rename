# OmniRename - Advanced Batch File Renaming Tool

OmniRename is a powerful and flexible batch file renaming tool built with modern C++17. It provides a comprehensive set of features for renaming files in bulk, with a focus on data security, reversibility, and ease of use.

## Features

### 1. Advanced File Scanning & Filtering
- Recursive directory traversal
- Filter by file extensions
- Filter by file size range
- Filter by file attributes (read-only, hidden)

### 2. Comprehensive String Editing
- Insert text at beginning, end, or any position
- Delete specific character ranges or character sets
- Replace all or first occurrence of a string
- Trim whitespace and invisible characters

### 3. Regular Expression Support
- Advanced pattern matching and replacement
- Capture group support
- Multiple case conversion options (uppercase, lowercase, title case, swap case)

### 4. Serialization & Randomization
- Customizable counters (start value, increment, padding)
- Random string generation (custom length, character sets)
- UUID generation for unique naming

### 5. Metadata-based Renaming
- Use file creation, modification, or access times
- Customizable timestamp formatting

### 6. File Organization
- Create new directories based on naming rules
- Move files to new locations during renaming

### 7. Conflict Detection & Safety
- Automatic detection of illegal characters
- Pre-rename conflict checking
- Multiple conflict resolution strategies (rename copy, skip, abort, overwrite)

### 8. Preview & Undo System
- Detailed preview of changes before execution
- Comprehensive operation logging
- Full undo capability for all operations

## Installation

### Prerequisites
- CMake 3.15 or higher
- C++17 compatible compiler (GCC 7+, Clang 5+, MSVC 2017+)

### Building

```bash
mkdir build
cd build
cmake ..
cmake --build .
```

### Installing

```bash
cmake --install .
```

## Usage

### Command Line Interface

```bash
omnirename [options] <directory>
```

### Options

```
-h, --help              Show help message
-r, --recursive         Recursively scan subdirectories
-e, --extension <ext>   Filter files by extension (multiple allowed)
-m, --min-size <bytes>  Minimum file size
-M, --max-size <bytes>  Maximum file size
-H, --include-hidden    Include hidden files
-R, --include-readonly  Include read-only files
-p, --prefix <text>     Add prefix to filenames
-s, --suffix <text>     Add suffix to filenames
-t, --timestamp <fmt>   Add timestamp (format: %Y%m%d_%H%M%S)
-c, --counter <start>   Add counter starting from <start>
-u, --uuid              Add UUID to filenames
-l, --lowercase         Convert to lowercase
-U, --uppercase         Convert to uppercase
-T, --titlecase         Convert to title case
-w, --trim              Trim whitespace
-P, --preview           Preview changes without modifying files
--undo                  Undo last rename operation
```

### Examples

1. Rename photos with counter:
```bash
omnirename -r -p "IMG_" -c 1 ./photos
```

2. Add timestamp to images:
```bash
omnirename -e .jpg -e .png -t "%Y%m%d_%H%M%S" ./images
```

3. Normalize filenames:
```bash
omnirename -l -w ./documents
```

4. Preview changes:
```bash
omnirename -r -p "backup_" -P ./files
```

5. Undo last operation:
```bash
omnirename --undo
```

## Architecture

OmniRename uses a modular, object-oriented design:

- **FileScanner**: Scans directories and filters files
- **StringEditor**: Performs string manipulation operations
- **NamingRule**: Generates names using counters, random strings, UUIDs, and timestamps
- **ConflictResolver**: Detects and resolves filename conflicts
- **OperationHistory**: Records operations for preview and undo
- **OmniRename**: Main application class that integrates all modules

## Safety Features

- **Pre-rename preview**: All changes are shown before execution
- **Conflict detection**: Automatic detection of duplicate filenames
- **Undo capability**: All operations can be rolled back
- **Logging**: Detailed logs of all operations are saved
- **Illegal character cleaning**: Automatic removal of OS-prohibited characters

## License

MIT License
