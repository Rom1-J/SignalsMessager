#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <string.h>

// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define MAX_BITS 65536

// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

typedef enum {
    STATE_IDLE,
    STATE_RECV_LENGTH,
    STATE_RECV_MSG
} recv_state_t;

// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

static volatile recv_state_t state = STATE_IDLE;
static volatile sig_atomic_t bit_count = 0;
static volatile sig_atomic_t msg_size = 0;

static volatile char bit_buffer[MAX_BITS];

// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

static void handle_sigcont(const int sig) {
    (void)sig;
    
    if (state == STATE_IDLE) {
        fprintf(stderr, "[Receiver] Ready to receive message length\n");
        state = STATE_RECV_LENGTH;
        bit_count = 0;
    } else if (state == STATE_RECV_LENGTH) {
        if (bit_count < 32) {
            fprintf(stderr, "[Receiver] Error: message length too short\n");
            exit(EXIT_FAILURE);
        }

        unsigned int size = 0;

        for (int i = 0; i < 32; i++) {
            size = (size << 1) | (bit_buffer[i] - '0');
        }

        msg_size = (sig_atomic_t)size;
        fprintf(stderr, "[Receiver] Expecting message of %d bytes\n", msg_size);

        state = STATE_RECV_MSG;
        bit_count = 0;
    }
}

// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

static void handle_bit(const int sig) {
    if (state == STATE_IDLE) return;
    if (bit_count >= MAX_BITS) return;
    
    bit_buffer[bit_count++] = sig == SIGUSR1 ? '0' : '1';
}

// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

static void handle_sigterm(const int sig) {
    (void)sig;

    fprintf(stderr, "[Receiver] Received SIGTERM, stopping...\n");

    if (state == STATE_IDLE || bit_count == 0) {
        fprintf(stderr, "[Receiver] No data received.\n");
        exit(EXIT_SUCCESS);
    }

    if (state == STATE_RECV_LENGTH) {
        fprintf(stderr, "[Receiver] Error: got SIGTERM before message started.\n");
        exit(EXIT_FAILURE);
    }

    const int expected_bits = msg_size * 8;
    int usable_bits = bit_count;

    if (usable_bits > expected_bits) {
        fprintf(stderr, "[Receiver] Warning: message truncated (too many bits)\n");
        usable_bits = expected_bits;
    } else if (usable_bits < expected_bits) {
        fprintf(
            stderr,
            "[Receiver] Warning: message ended early (%d/%d bits)\n",
            usable_bits,
            expected_bits
        );
    }

    printf("[Receiver] Message received: ");

    for (int i = 0; i + 7 < usable_bits; i += 8) {
        char byte_str[9];

        memcpy(byte_str, (const void *)&bit_buffer[i], 8);

        byte_str[8] = '\0';

        const char c = (char) strtol(byte_str, nullptr, 2);

        putchar(c);
    }

    putchar('\n');
    fflush(stdout);
}

// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

int main(void) {
    printf("[Receiver] PID: %d\n", getpid());
    fflush(stdout);

    struct sigaction sa = {nullptr};

    sa.sa_handler = handle_sigcont;
    sigaction(SIGCONT, &sa, nullptr);

    sa.sa_handler = handle_bit;
    sigaction(SIGUSR1, &sa, nullptr);
    sigaction(SIGUSR2, &sa, nullptr);

    sa.sa_handler = handle_sigterm;
    sigaction(SIGTERM, &sa, nullptr);

    while (1) {
        pause();
    }

    return 0;
}
