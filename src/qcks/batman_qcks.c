#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/* On SVLTE the two modems discover each other during startup. Start the
 * MDM9600 loader after the MSM8660 leaves reset. Waiting for its RPC
 * services instead would deadlock with external modem startup. */
static void wait_for_msm_modem(void) {
    struct pollfd modem = {
        .fd = open("/sys/devices/platform/pil_modem/pil2/state", O_RDONLY | O_CLOEXEC),
        .events = POLLPRI,
    };
    char state[16];

    if (modem.fd < 0) {
        perror("qcks: open MSM modem state");
        return;
    }
    /* Reading first arms sysfs notifications, including a change just
     * before poll(). Bound the wait if the internal modem fails to boot. */
    if (read(modem.fd, state, sizeof(state)) == 8 && !memcmp(state, "OFFLINE\n", 8)) {
        if (poll(&modem, 1, 20000) == 0)
            fprintf(stderr, "qcks: timed out waiting for MSM modem\n");
    }
    close(modem.fd);
}

int main(int argc, char **argv) {
    (void)argc;
    wait_for_msm_modem();
    argv[0] = "/system/bin/qcks";
    execv(argv[0], argv);
    perror("execv /system/bin/qcks");
    return 127;
}
