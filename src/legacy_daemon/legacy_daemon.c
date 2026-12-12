/* Enter the service domain using a PIE binary without text relocations. */
#include <stdio.h>
#include <unistd.h>

#ifndef LEGACY_DAEMON
#error LEGACY_DAEMON must name the vendor executable
#endif

#ifdef WAIT_FOR_MSM_MODEM
#include <fcntl.h>
#include <poll.h>
#include <string.h>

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
#endif

int main(int argc, char **argv) {
    (void)argc;
#ifdef WAIT_FOR_MSM_MODEM
    wait_for_msm_modem();
#endif
    execv("/system/vendor/libexec/batman/" LEGACY_DAEMON, argv);
    perror("execv " LEGACY_DAEMON);
    return 127;
}
