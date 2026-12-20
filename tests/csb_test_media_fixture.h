#ifndef CSB_TEST_MEDIA_FIXTURE_H
#define CSB_TEST_MEDIA_FIXTURE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* CI hosts may lack the original archive. A present archive with a bad
 * member or digest still fails the test. */
static inline int csb_test_media_container_present(const char *path)
{
    const char *separator;
    char *container;
    FILE *file;
    size_t length;
    if (!path || !*path) return 0;
    separator = strstr(path, "::");
    length = separator ? (size_t)(separator - path) : strlen(path);
    container = malloc(length + 1u);
    if (!container) return 1;
    memcpy(container, path, length);
    container[length] = 0;
    file = fopen(container, "rb");
    free(container);
    if (!file) return 0;
    fclose(file);
    return 1;
}

#endif
