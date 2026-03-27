# newfs - A Simple File System Implementation

`newfs` is a custom, from-scratch file system designed for educational purposes and experimental kernel development. It follows a traditional Unix-like structure with a superblock, inodes, and data blocks.

## Features

- **Block-based Architecture**: Uses a fixed block size of 4096 bytes.
- **Inode Management**: Supports up to a fixed number of inodes defined during formatting.
- **Bitmap Tracking**: Efficiently tracks free blocks and inodes using bitmaps.
- **Core Utilities**: Includes tools for formatting (`mkfs`) and interacting (`mount`, `ls`, `touch`, `info`) with disk images.

## Project Structure

- `src/`: Core implementation of the file system logic and utility source code.
- `include/`: Header files defining the disk structure and internal APIs.
- `examples/`: Example programs demonstrating how to use the file system.
- `Makefile`: Build system for compiling the utilities and managing the disk image.

## Getting Started

### Prerequisites

- **GCC**: C compiler for building the utilities.
- **QEMU Utils**: Required for `qemu-img` to create the disk image.

### Building the Project

To compile all the utilities:

```bash
make
```

To create a fresh 512MB disk image:

```bash
make img
```

### Formatting the Disk

Once the disk image (`sd.img`) is created, format it with `newfs`:

```bash
./mkfs sd.img
```

### Interacting with the File System

The `mount` utility provides a CLI to interact with the `newfs` image. Note that this doesn't perform a VFS mount; it provides direct interaction with the image.

#### List Directory Contents

```bash
./mount sd.img -ls /
```

#### Read a File

```bash
./mount sd.img -cat <filename>
```

#### Write to a File

```bash
./mount sd.img -echo <filename> "Your content here"
```

## Technical Details

- **Magic Number**: `0x143`
- **Block Size**: 4096 bytes
- **Inode Size**: 128 bytes
- **Direct Pointers**: 12 per inode
- **Indirect Pointers**: 1 per inode
- **Root Inode**: 1

## Cleanup

To remove compiled binaries and object files:

```bash
make clean
```

To remove all artifacts including the disk image:

```bash
make distclean
```
