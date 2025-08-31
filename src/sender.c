#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <string.h>
#include <stdint.h>

// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

static void send_bit(const pid_t pid, const int bit) {
    const int sig = bit == 0 ? SIGUSR1 : SIGUSR2;
    if (kill(pid, sig) == -1) {
        perror("kill");
        exit(EXIT_FAILURE);
    }
    usleep(1 * 1000); // 1ms
}

// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

static void send_length(const pid_t pid, const uint32_t length) {
    for (int bit = 31; bit >= 0; bit--) {
        const int value = length >> bit & 1U;
        send_bit(pid, value);
    }
}

// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

int main(const int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <receiver-pid> <message>\n", argv[0]);
        return EXIT_FAILURE;
    }

    const pid_t receiver_pid = atoi(argv[1]);
    const char *const message = argv[2];

    const uint32_t msg_len = (uint32_t)strlen(message);

    if (kill(receiver_pid, SIGCONT) == -1) {
        perror("kill(SIGCONT)");
        return EXIT_FAILURE;
    }

    send_length(receiver_pid, msg_len);

    if (kill(receiver_pid, SIGCONT) == -1) {
        perror("kill(SIGCONT)");
        return EXIT_FAILURE;
    }
    usleep(100000);

    for (size_t i = 0; i < msg_len; i++) {
        const unsigned char c = (unsigned char)message[i];

        for (int bit = 7; bit >= 0; bit--) {
            const int value = c >> bit & 1;
            send_bit(receiver_pid, value);
        }
    }

    if (kill(receiver_pid, SIGTERM) == -1) {
        perror("kill(SIGTERM)");
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
