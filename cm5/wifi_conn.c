#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

/*
looks for an online device with Wi-Fi on. returns 1 for found ssid and populated the pointer, 0 for none

size_t = unsigned int
popen = opens a process/pipeline
nmcli = networkmanager command line interface
awk = text processing language
fgets = reads a line from stream
pclose = close pipeline
*/
int find_uet(char *ssid, size_t len) {
        FILE *f = popen(
                "nmcli -t -f SSID dev wifi list | awk -F: '$1 ~ /^UET-/ {print $1; exit}'", "r" //| = pipeline output into to another command, -F: use : as the seperator,  ~ checks equivalancy
                ); // points to output of command/pipeline
                // -t terse mode, -f = fields, dev = network device, list = scan nearby networks
                //| = pipeline output into to another command, -F: use : as the seperator,  ~ checks equivalancy

        if (!f) return 0; //if nothing provided, no matching W-Fi

        if (fgets(ssid, len, f) != NULL) { //if found Wi-Fi, grab and store into ssid
                ssid[strcspn(ssid, "\n")] = 0;  //strip newline
                pclose(f);
                return strlen(ssid) > 0; //return with found ssid
        }

        pclose(f); //if above process not run, then not found and return 0
        return 0;
}

/*
connect to the ssid

snprintf = stores arguments in memory
system = executes command through OS command shell, returns result of command
*/
int conn_ssid(const char *ssid) {
        char cmd[256];
        const char *psw = "12345678";

        // Remove any stale saved profile for this SSID first (ignore errors if none exists)
        snprintf(cmd, sizeof(cmd), "nmcli connection delete \"%s\" > /dev/null 2>&1", ssid);
        system(cmd);

        snprintf(cmd, sizeof(cmd),
                "nmcli dev wifi connect \"%s\" password \"%s\"", //attempt to connect to found network
                ssid, psw);

        return system(cmd) == 0; // 0 means success, anything else = error
}

/*
loop every 3 seconds to keep checking for connection, once connected end function
*/
void wait_wifi(void) {
        char ssid[64];
        while (1) {
                if (find_uet(ssid, sizeof(ssid))) {
                        if (conn_ssid(ssid)) {
                                printf("Connected to %s\n", ssid);
                                return; //once connected, end function
                        }
                }
                sleep(3);  // rescan interval
        }
}