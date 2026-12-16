#include "proxy.h"
#include <assert.h>
#include <stdio.h>

#define WIRE_LEN(s) ((int)sizeof(s) - 1)

static int parse_header(const char *wire, int len, int *total) {
    char cmd[64];
    const char *key;
    int cmdlen, keylen, argc;
    return resp_parse_header(wire, len, cmd, &cmdlen, &key, &keylen, &argc, total);
}

int main(void) {
    int total;
    const char valid[] = "*2\r\n$3\r\nGET\r\n$3\r\nkey\r\n";
    assert(parse_header(valid, WIRE_LEN(valid), &total) == WIRE_LEN(valid));
    assert(total == WIRE_LEN(valid));
    assert(parse_header("", 0, &total) == 0);
    const char incomplete[] = "*2\r\n$3\r\nGET\r\n$3\r\nke";
    assert(parse_header(incomplete, WIRE_LEN(incomplete), &total) == 0);

    /* Neither a huge valid number nor a number that wraps atoi() may be
     * interpreted as a small, fully buffered request. */
    const char huge_key[] = "*2\r\n$3\r\nGET\r\n$2147483647\r\nx\r\n";
    assert(parse_header(huge_key, WIRE_LEN(huge_key), &total) == -1);
    const char wrapped_key[] = "*2\r\n$3\r\nGET\r\n$4294967299\r\nkey\r\n";
    assert(parse_header(wrapped_key, WIRE_LEN(wrapped_key), &total) == -1);
    const char malformed[] = "*2x\r\n$3\r\nGET\r\n$3\r\nkey\r\n";
    assert(parse_header(malformed, WIRE_LEN(malformed), &total) == -1);

    const char null_bulk[] = "$-1\r\n";
    const char partial_bulk[] = "$4\r\nabc";
    const char huge_bulk[] = "$2147483647\r\n";
    const char wrapped_bulk[] = "$4294967299\r\nkey\r\n";
    const char huge_map[] = "%1073741824\r\n";
    const char nested[] = "*1\r\n+OK\r\n";
    assert(resp_response_len(null_bulk, WIRE_LEN(null_bulk)) == WIRE_LEN(null_bulk));
    assert(resp_response_len(partial_bulk, WIRE_LEN(partial_bulk)) == 0);
    assert(resp_response_len(huge_bulk, WIRE_LEN(huge_bulk)) == -1);
    assert(resp_response_len(wrapped_bulk, WIRE_LEN(wrapped_bulk)) == -1);
    assert(resp_response_len(huge_map, WIRE_LEN(huge_map)) == -1);
    assert(resp_response_len(nested, WIRE_LEN(nested)) == WIRE_LEN(nested));
    puts("RESP parser tests passed");
    return 0;
}
