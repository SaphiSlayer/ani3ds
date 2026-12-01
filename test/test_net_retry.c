#include <assert.h>
#include <stdio.h>
#include "../vp/net_retry.h"
int main(void) {
    assert(!net_retryable(CURLE_SSL_CONNECT_ERROR, 0));
    assert(!net_retryable(CURLE_PEER_FAILED_VERIFICATION, 0));
    assert(net_tls_error(CURLE_SSL_CONNECT_ERROR));
    assert(net_tls_error(CURLE_PEER_FAILED_VERIFICATION));
    assert(net_retryable(CURLE_COULDNT_CONNECT, 0));
    assert(net_retryable(CURLE_OPERATION_TIMEDOUT, 0));
    assert(net_retryable(CURLE_RECV_ERROR, 200));
    assert(!net_retryable(CURLE_RECV_ERROR, 403));
    assert(!net_retryable(CURLE_OUT_OF_MEMORY, 0));
    assert(!net_retryable(CURLE_ABORTED_BY_CALLBACK, 0));
    puts("network retry classification: PASS");
}
