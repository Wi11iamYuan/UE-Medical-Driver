#include <stdio.h>
#include <unistd.h>
#include <gst/gst.h>
#include "wifi_conn.h"
#include "vid_decod.h"

#define UDP_PORT 5600

int main(int argc, char *argv[]) {
    setbuf(stdout, NULL);
    gst_init(&argc, &argv);

    while (1) {
        wait_wifi();  // blocks until connected to a UET- device

        if (start_pipe(UDP_PORT) == 0) {
            check_pipe();  // blocks until stream drops or ends
        }

        printf("Stream lost or pipeline failed, retrying wifi + pipeline...\n");
        sleep(1);
    }

    return 0;
}