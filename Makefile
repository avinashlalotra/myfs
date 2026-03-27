CC = gcc
CFLAGS = -g -O0 -Wall -Wextra -Iinclude

# Source files
SRC = src/newfs.c src/hlist.c src/mkfs.c  src/mount.c src/info.c

# Object files
OBJ = $(SRC:.c=.o)

# Programs to build
PROGS = mkfs ls touch mount info

all: $(PROGS)

# ------------------------------------------------------------
# Program build rules
# ------------------------------------------------------------

mkfs: src/mkfs.o src/newfs.o
	$(CC) $(CFLAGS) $^ -o $@

ls: examples/ls.o src/newfs.o
	$(CC) $(CFLAGS) $^ -o ls

touch: examples/touch.o src/newfs.o
	$(CC) $(CFLAGS) $^ -o touch

mount: src/mount.o src/newfs.o src/hlist.o src/ops.c src/inode_service.c
	$(CC) $(CFLAGS) $^ -o $@

info: src/info.o src/newfs.o
	$(CC) $(CFLAGS) $^ -o $@

img:
	qemu-img create sd.img 512M

# ------------------------------------------------------------
# Generic object file rule
# ------------------------------------------------------------
src/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@
examples/%.o: examples/%.c
	$(CC) $(CFLAGS) -c $< -o $@


# ------------------------------------------------------------
# Clean rules
# ------------------------------------------------------------
clean:
	rm -f src/*.o $(PROGS) examples/*.o ls

distclean: clean
	rm -f sd.img
