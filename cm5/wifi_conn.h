#ifndef WIFI_H // guards to prevent redefenition errors
#define WIFI_H

int find_uet(char *ssid, size_t len);
int conn_ssid(const char *ssid);
void wait_wifi(void);

#endif