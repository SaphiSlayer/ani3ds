#include <assert.h>
#include <string.h>
#include "../vp/http_range.h"
#define CHECK(s, off, want) assert(http_range_parse(s, sizeof(s)-1, off, &total) && total == want)
#define BAD(s, off) assert(!http_range_parse(s, sizeof(s)-1, off, &total))
int main(void)
{
    int64_t total = -1;
    CHECK(" bytes 0-99/100\r\n", 0, 100);
    CHECK(" bytes 100-199/200\r\n", 100, 200);
    CHECK("bytes 99-99/*", 99, -1);
    BAD("bytes 0-99/100", 100);
    BAD("bytes 100-99/200", 100);
    BAD("bytes 100-200/200", 100);
    BAD("bytes 100-199/200 trailing", 100);
    BAD("bytes 9223372036854775808-99/*", 0);
    BAD("bytes 100-199/9223372036854775808", 100);
    BAD("bytes */100", 0);
    BAD("bytes 100-199", 100);
    BAD("", 0);
    assert(http_length_parse(" 123\r\n", 6, &total) && total == 123);
    assert(!http_length_parse(" -1", 3, &total));
    assert(!http_length_parse("9223372036854775808", 19, &total));
    const char nonnul[] = {'b','y','t','e','s',' ','0','-','0','/','1'};
    assert(http_range_parse(nonnul, sizeof nonnul, 0, &total) && total == 1);
    return 0;
}
