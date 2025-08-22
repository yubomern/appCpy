#include "readconf.h"

Data global_data;
pthread_mutex_t data_mutex = PTHREAD_MUTEX_INITIALIZER;

typedef enum {
    STATE_INIT,
    STATE_RUNNING,
    STATE_RELOADING,
    STATE_ERROR
} State;

void read_config(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        perror("Failed to open config file");
        return;
    }

    char line[MAX_BUF_DATA];
    pthread_mutex_lock(&data_mutex);

    while (fgets(line, sizeof(line), file)) {
        if (strncmp(line, "video_source=", 13) == 0) {
            strncpy(global_data.video_url, line + 13, MAX_BUF_DATA);
            global_data.video_url[strcspn(global_data.video_url, "\r\n")] = 0;
        } else if (strncmp(line, "mount_point=", 12) == 0) {
            strncpy(global_data.mount_point, line + 12, MAX_BUF_DATA);
            global_data.mount_point[strcspn(global_data.mount_point, "\r\n")] = 0;
        } else if (strncmp(line, "destination_port=", 17) == 0) {
            global_data.destination_port = atoi(line + 17);
        } else if (strncmp(line, "overlay_text=", 13) == 0) {
            strncpy(global_data.overlay_text, line + 13, MAX_BUF_DATA);
            global_data.overlay_text[strcspn(global_data.overlay_text, "\r\n")] = 0;
        }
    }

    pthread_mutex_unlock(&data_mutex);
    fclose(file);
}

void *config_thread(void *arg) {
    State state = STATE_INIT;

    while (1) {
        switch (state) {
            case STATE_INIT:
                printf("[INIT] Loading configuration...\n");
                read_config("conf_test.txt");
                state = STATE_RUNNING;
                break;

            case STATE_RUNNING:
                printf("[RUNNING] Video URL: %s\n", global_data.video_url);
                printf("[RUNNING] Mount Point: %s\n", global_data.mount_point);
                printf("[RUNNING] Destination Port: %d\n", global_data.destination_port);
                printf("[RUNNING] Overlay Text: %s\n", global_data.overlay_text);

                sleep(5);  // Wait before rechecking
                state = STATE_RELOADING;
                break;

            case STATE_RELOADING:
                printf("[RELOADING] Checking for config updates...\n");
                read_config("conf_test.txt");
                state = STATE_RUNNING;
                break;

            case STATE_ERROR:
                fprintf(stderr, "[ERROR] Something went wrong.\n");
                exit(EXIT_FAILURE);
        }
    }

    return NULL;
}

int mainrun() {
    pthread_t thread_id;

    // Initialize default config
    memset(&global_data, 0, sizeof(global_data));

    if (pthread_create(&thread_id, NULL, config_thread, NULL) != 0) {
        perror("Failed to create config thread");
        return EXIT_FAILURE;
    }

    // Join thread (infinite loop inside)
    pthread_join(thread_id, NULL);
    return 0;
}
