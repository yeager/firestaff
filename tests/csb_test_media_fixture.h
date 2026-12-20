#ifndef CSB_TEST_MEDIA_FIXTURE_H
#define CSB_TEST_MEDIA_FIXTURE_H

#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <sys/stat.h>

/* A virtual member is not a physical file. Skip only a missing container;
 * inaccessible files, invalid archives and missing members must reach validation. */
static inline int csb_test_media_container_missing(const char *path)
{
    char container[2048];
    const char *member;
    size_t length;
    struct stat status;

    if (!path || !path[0]) return 1;
    member = strstr(path, "::");
    length = member ? (size_t)(member - path) : strlen(path);
    if (!length || length >= sizeof(container)) return 0;
    memcpy(container, path, length);
    container[length] = '\0';
    if (stat(container, &status) == 0) return 0;
    return errno == ENOENT || errno == ENOTDIR;
}

static inline int csb_test_media_container_present(const char *path)
{
    return !csb_test_media_container_missing(path);
}

#endif
