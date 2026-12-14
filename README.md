# MP3 Tag Reader and Editor

## Description
A C programming project used to read and edit ID3 metadata tags in MP3 audio files using binary file handling.

## Features
- View ID3v1.0, ID3v1.1, ID3v2.2 and ID3v2.3 tags.
- Edit Title, Artist, Album, Year, Genre, Comment and Track.
- Supports command-line and interactive menu modes.
- Input validation.
- Safe editing using a temporary file.
- Built-in help and version options.

## Technologies Used
- C Programming
- File Handling
- Pointers
- Structures
- Linux

## Project Files
- `main.c` – Main function and menu handling.
- `view.c` – Reads and displays MP3 tags.
- `edit.c` – Edits MP3 tags.

## Compilation
```bash
gcc main.c view.c edit.c -o we
```

## Execution
```bash
./we
./we -h
./we -v
./we sample.mp3
./we -t "New Title" sample.mp3
```

## Command-Line Options
| Option | Description |
|---|---|
| -t | Modify Title |
| -T | Modify Track |
| -a | Modify Artist |
| -A | Modify Album |
| -y | Modify Year |
| -c | Modify Comment |
| -g | Modify Genre |
| -h | Display Help |
| -v | Display Version |

## Concepts Learned
- Binary File Handling
- Reading and Writing Files
- Command-Line Arguments
- String Handling
- Input Validation
- Modular Programming

## Limitations
- ID3v2.4 tags are not supported.

## Author
**M. Rupa Mani Latha**
