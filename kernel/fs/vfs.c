#include <fs/vfs.h>
#include <mm/heap.h> // for kmalloc
#include <drivers/serial.h>

static vfs_node_t *root_node = NULL;

// todo: (far future) make it better
// string copy function for vfs_node names
static void vfs_strcpy(char *dest, const char *src) {
    while ((*dest++ = *src++));
}

void vfs_init(void) {
    // allocate mem for root node
    root_node = (vfs_node_t *)kmalloc(sizeof(vfs_node_t));
    if (!root_node) {
        serial_puts("[VFS] FATAL: Failed to allocate root node!\n");
        return;
    }

    vfs_strcpy(root_node->name, "/");
    root_node->mask = 0755;
    root_node->flags = VFS_DIRECTORY;
    root_node->length = 0;
    root_node->read = NULL;
    root_node->write = NULL;
    root_node->open = NULL;
    root_node->close = NULL;
    root_node->parent = NULL;
    root_node->children = NULL;
    root_node->next = NULL;

    serial_puts("[VFS] Virtual File System initialized with root '/'.\n");
}

vfs_node_t *vfs_get_root(void) {
    return root_node;
}

uint32_t vfs_read(vfs_node_t *node, uint32_t offset, uint32_t size, uint8_t *buffer) {
    if (node && node->read) {
        return node->read(node, offset, size, buffer);
    }
    return 0;
}

uint32_t vfs_write(vfs_node_t *node, uint32_t offset, uint32_t size, uint8_t *buffer) {
    if (node && node->write) {
        return node->write(node, offset, size, buffer);
    }
    return 0;
}