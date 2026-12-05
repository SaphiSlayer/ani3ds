#include <assert.h>
#include "../vp/avcc.h"

int main(void)
{
    const uint8_t good[] = {1, 0x61, 2, 0x06, 0x10};
    const uint8_t short_prefix[] = {0, 0, 0};
    const uint8_t too_big[] = {0xff, 0xff, 0xff, 0xff, 0x61};
    const uint8_t zero[] = {0};
    const uint8_t bad_header[] = {1, 0xe1};
    const uint8_t config[] = {1, 100, 0, 31, 0xff, 0xe1, 0, 1, 0x67, 1, 0, 1, 0x68};
    const uint8_t wrong_type[] = {1, 100, 0, 31, 0xff, 0xe1, 0, 1, 0x68, 0};
    size_t off = 0, len = 0;
    const uint8_t *nal = 0;
    assert(avcc_next_nal(good, sizeof good, &off, 1, &nal, &len) == 1 && off == 2 && len == 1 && nal[0] == 0x61);
    assert(avcc_next_nal(good, sizeof good, &off, 1, &nal, &len) == 1 && off == 5 && len == 2);
    assert(avcc_next_nal(good, sizeof good, &off, 1, &nal, &len) == 0);
    off = 0;
    assert(avcc_next_nal(short_prefix, sizeof short_prefix, &off, 4, &nal, &len) == -1 && off == 0);
    assert(avcc_next_nal(too_big, sizeof too_big, &off, 4, &nal, &len) == -1 && off == 0);
    assert(avcc_next_nal(zero, sizeof zero, &off, 1, &nal, &len) == -1);
    assert(avcc_next_nal(bad_header, sizeof bad_header, &off, 1, &nal, &len) == -1);
    assert(avcc_next_nal(good, sizeof good, &off, 0, &nal, &len) == -1);
    assert(avcc_next_nal(good, sizeof good, &off, 5, &nal, &len) == -1);
    assert(avcc_config_valid(config, sizeof config));
    assert(!avcc_config_valid(config, sizeof config - 1));
    assert(!avcc_config_valid(config, 9));
    assert(!avcc_config_valid(wrong_type, sizeof wrong_type));
    for (size_t i = 0; i < sizeof config; i++) assert(!avcc_config_valid(config, i));
    return 0;
}
