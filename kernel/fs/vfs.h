#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#define VFS_FILE       0x01
#define VFS_DIRECTORY  0x02
#define VFS_MOUNTPOINT 0x03

struct vfs_node;

// func pointer sigs for read, write, open, close
typedef uint32_t (*read_type_t)(struct vfs_node *node, uint32_t offset, uint32_t size, uint8_t *buffer);
typedef uint32_t (*write_type_t)(struct vfs_node *node, uint32_t offset, uint32_t size, uint8_t *buffer);
typedef void     (*open_type_t)(struct vfs_node *node);
typedef void     (*close_type_t)(struct vfs_node *node);

typedef struct vfs_node {
    char name[128];
    uint32_t mask;        // permissions
    uint32_t flags;       // VFS_FILE, VFS_DIRECTORY, etc.
    uint32_t length;      // size in bytes
    uint32_t impl;        // implementation-specific data
    
    read_type_t read;
    write_type_t write;
    open_type_t open;
    close_type_t close;

    struct vfs_node *ptr; // Used for mountpoints or symlinks
    struct vfs_node *parent;
    struct vfs_node *children;
    struct vfs_node *next;
} vfs_node_t;

void vfs_init(void);
vfs_node_t *vfs_get_root(void);
uint32_t vfs_read(vfs_node_t *node, uint32_t offset, uint32_t size, uint8_t *buffer);
uint32_t vfs_write(vfs_node_t *node, uint32_t offset, uint32_t size, uint8_t *buffer);