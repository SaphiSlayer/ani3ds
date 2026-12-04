/* Host stand-ins for the libctru calls exercised by test_mvd_render.c. */
#ifndef ANI3DS_TEST_3DS_H
#define ANI3DS_TEST_3DS_H
#include <stdbool.h>
#include <stdint.h>
typedef int32_t Result;
typedef struct { int unused; } MVDSTD_Config;
#define MVD_STATUS_OK   0x17000
#define MVD_STATUS_BUSY 0x17002
Result mvdstdRenderVideoFrame(MVDSTD_Config *config, bool wait);
void svcSleepThread(int64_t ns);
#endif
