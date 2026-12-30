# bushell

A Unix-like shell written in C. It runs on its own in-memory file system with directories, files, hard links and symbolic links.

Built with a teammate in Fall 2026 for CMPE 230 (Systems Programming) at Boğaziçi University.

## Example

```text
user@boun: /$ mkdir docs
user@boun: /$ echo "hello world" > docs/a.txt
user@boun: /$ ln docs/a.txt b.txt
user@boun: /$ echo more >> b.txt
user@boun: /$ cat docs/a.txt
hello world
more
user@boun: /$ tree
/
  b.txt
  docs/
    a.txt
```

## Features

- Commands: `pwd`, `cd`, `ls [-a]`, `tree`, `echo`, `cat`, `du`, `mkdir`, `touch`, `rm`, `cp`, `mv`, `ln [-s]`, `exit`
- Output redirection with `>` and `>>`
- Tokenizer with double quotes and escape characters
- Hard links that share an inode with reference counting
- Symbolic links with a depth limit to stop infinite loops
- Absolute and relative paths, including `.` and `..`

## Structure

| File | Role |
|---|---|
| `main.c` | Input loop and redirection |
| `parser.c` | Tokenizer |
| `path.c` | Path and symlink resolution |
| `fs.c` | In-memory file system and memory management |
| `commands.c` | Shell commands |
| `output.c` | Output capture |

## Build and run

Requires GCC and GNU Make.

```bash
make
./bushell
```
