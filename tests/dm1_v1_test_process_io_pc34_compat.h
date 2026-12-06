#ifndef DM1_V1_TEST_PROCESS_IO_PC34_COMPAT_H
#define DM1_V1_TEST_PROCESS_IO_PC34_COMPAT_H
/* Test-only portability for existing same-pool adoption calls. Both use
 * overwrite=1; this adapter changes neither test state nor engine code. */
#if defined(_WIN32)
#include <stdlib.h>
#include <io.h>
static inline int dm1_test_setenv_pc34(const char *name,const char *value,int overwrite)
{
    (void)overwrite;
    return _putenv_s(name,value);
}
#define setenv dm1_test_setenv_pc34
#define unlink _unlink
#else
#include <unistd.h>
#endif
#endif
