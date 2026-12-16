#include "proxy.h"
#include <assert.h>
#include <stdio.h>

static char *nested_reply(int depth, int *len) {
    *len = depth * 4 + 5;
    char *buf = malloc((size_t)*len);
    assert(buf);
    for (int i = 0; i < depth; i++) memcpy(buf + i * 4, "*1\r\n", 4);
    memcpy(buf + depth * 4, "+OK\r\n", 5);
    return buf;
}

int main(void) {
    int len;
    char *buf = nested_reply(1024, &len);
    assert(resp_response_len(buf, len) == len);
    char *out;
    int out_len;
    assert(resp3_downgrade(buf, len, -1, &out, &out_len) == 0);
    assert(out_len == len);
    free(out);
    free(buf);

    buf = nested_reply(1025, &len);
    assert(resp_response_len(buf, len) == -1);
    assert(resp3_downgrade(buf, len, -1, &out, &out_len) == -1);
    free(buf);

    buf = nested_reply(20000, &len);
    assert(resp_response_len(buf, len) == -1);
    free(buf);
    puts("RESP depth tests passed");
    return 0;
}
