#ifndef READCONF_H
#define READCONF_H

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>

#define MAX_BUF_DATA (1024 << 4)  // 16 KB

typedef struct {
    char video_url[MAX_BUF_DATA];
    char mount_point[MAX_BUF_DATA];
    int destination_port;
    char overlay_text[MAX_BUF_DATA];
} Data;

extern Data global_data;
extern pthread_mutex_t data_mutex;

void read_config(const char *filename);
void *config_thread(void *arg);

#endif
