#include <gst/gst.h>
#include <gst/rtsp-server/rtsp-server.h>
#include <glib.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>

#define CONFIG_FILE "config.txt"
#define MAX_BUF 4096
#define RTSP_PORT 8554

typedef struct {
    gchar video1[512];
    gchar video2[512];
    gint switch_interval;
    GMutex lock;
    GstElement *selector;
    gboolean current_video;
    GMainLoop *loop;
    GstRTSPServer *server;
    pthread_t logger_thread;
    gchar overlay_text[256];
} AppState;

AppState app_state = {0};

// Thread to update dynamic overlay text
void *logger_thread_func(void *arg) {
    while (TRUE) {
        g_mutex_lock(&app_state.lock);
        snprintf(app_state.overlay_text, sizeof(app_state.overlay_text),
                 "Now Streaming: %s", app_state.current_video ? app_state.video2 : app_state.video1);
        g_mutex_unlock(&app_state.lock);
        sleep(5);
    }
    return NULL;
}

// Handle Ctrl+C (SIGINT)
static void handle_signal(int sig) {
    g_print("\n[Signal] Exiting...\n");
    g_main_loop_quit(app_state.loop);
}

// Switch video source every interval
static gboolean switch_video(gpointer data) {
    g_mutex_lock(&app_state.lock);
    if (app_state.selector) {
        const gchar *pad_name = app_state.current_video ? "sink_0" : "sink_1";
        GstPad *pad = gst_element_get_static_pad(app_state.selector, pad_name);
        if (pad) {
            g_object_set(app_state.selector, "active-pad", pad, NULL);
            g_print("[Switcher] Switched to: %s\n", app_state.current_video ? app_state.video1 : app_state.video2);
            app_state.current_video = !app_state.current_video;
            gst_object_unref(pad);
        }
    }
    g_mutex_unlock(&app_state.lock);
    return G_SOURCE_CONTINUE;
}

// Handle pad-added signals
static void on_pad_added(GstElement *src, GstPad *new_pad, gpointer data) {
    GstElement *queue = GST_ELEMENT(data);
    GstPad *sink_pad = gst_element_get_static_pad(queue, "sink");
    if (gst_pad_link(new_pad, sink_pad) != GST_PAD_LINK_OK) {
        g_printerr("[Error] Failed to link pad\n");
    }
    gst_object_unref(sink_pad);
}

// When media pipeline is created
static void media_configure(GstRTSPMediaFactory *factory, GstRTSPMedia *media, gpointer user_data) {
    GstElement *pipeline = gst_rtsp_media_get_element(media);

    g_mutex_lock(&app_state.lock);

    app_state.selector = gst_bin_get_by_name(GST_BIN(pipeline), "main_selector");
    GstElement *overlay = gst_bin_get_by_name(GST_BIN(pipeline), "text_overlay");

    if (!app_state.selector || !overlay) {
        g_printerr("[Error] Selector or Overlay element missing\n");
        g_mutex_unlock(&app_state.lock);
        gst_object_unref(pipeline);
        return;
    }

    GstElement *video1 = gst_element_factory_make("uridecodebin", "src1");
    GstElement *queue1 = gst_element_factory_make("queue", "queue1");

    GstElement *video2 = gst_element_factory_make("uridecodebin", "src2");
    GstElement *queue2 = gst_element_factory_make("queue", "queue2");

    if (!video1 || !queue1 || !video2 || !queue2) {
        g_printerr("[Error] Could not create elements\n");
        g_mutex_unlock(&app_state.lock);
        gst_object_unref(pipeline);
        return;
    }

    gchar *uri1 = g_strdup_printf("file://%s", app_state.video1);
    gchar *uri2 = g_strdup_printf("file://%s", app_state.video2);
    g_object_set(video1, "uri", uri1, NULL);
    g_object_set(video2, "uri", uri2, NULL);
    g_free(uri1);
    g_free(uri2);

    gst_bin_add_many(GST_BIN(pipeline), video1, queue1, video2, queue2, NULL);

    g_signal_connect(video1, "pad-added", G_CALLBACK(on_pad_added), queue1);
    g_signal_connect(video2, "pad-added", G_CALLBACK(on_pad_added), queue2);

    GstPad *srcpad1 = gst_element_get_static_pad(queue1, "src");
    GstPad *sinkpad1 = gst_element_request_pad_simple(app_state.selector, "sink_%u");
    gst_pad_link(srcpad1, sinkpad1);
    gst_object_unref(srcpad1);
    gst_object_unref(sinkpad1);

    GstPad *srcpad2 = gst_element_get_static_pad(queue2, "src");
    GstPad *sinkpad2 = gst_element_request_pad_simple(app_state.selector, "sink_%u");
    gst_pad_link(srcpad2, sinkpad2);
    gst_object_unref(srcpad2);
    gst_object_unref(sinkpad2);

    GstPad *active = gst_element_get_static_pad(app_state.selector, "sink_0");
    g_object_set(app_state.selector, "active-pad", active, NULL);
    gst_object_unref(active);

    // Update overlay text periodically
    g_timeout_add_seconds(1, (GSourceFunc) 
    [](gpointer user_data) -> gboolean {
        g_mutex_lock(&app_state.lock);
        GstElement *overlay = gst_bin_get_by_name(GST_BIN(gst_rtsp_media_get_element((GstRTSPMedia *)user_data)), "text_overlay");
        if (overlay) {
            g_object_set(overlay, "text", app_state.overlay_text, NULL);
        }
        g_mutex_unlock(&app_state.lock);
        return G_SOURCE_CONTINUE;
    }, media);

    g_mutex_unlock(&app_state.lock);
    gst_object_unref(pipeline);
}

// Read config.txt
void read_config() {
    FILE *file = fopen(CONFIG_FILE, "r");
    if (!file) {
        perror("[Error] Failed to open config.txt");
        exit(EXIT_FAILURE);
    }
    char line[MAX_BUF];
    while (fgets(line, sizeof(line), file)) {
        if (strncmp(line, "video1=", 7) == 0) {
            sscanf(line + 7, "%s", app_state.video1);
        } else if (strncmp(line, "video2=", 7) == 0) {
            sscanf(line + 7, "%s", app_state.video2);
        } else if (strncmp(line, "switch_interval=", 16) == 0) {
            app_state.switch_interval = atoi(line + 16);
        }
    }
    fclose(file);
    if (strlen(app_state.video1) == 0 || strlen(app_state.video2) == 0) {
        g_printerr("[Error] Missing video1 or video2 config\n");
        exit(EXIT_FAILURE);
    }
    if (app_state.switch_interval <= 0) app_state.switch_interval = 10;
}

// Main entry point
int main(int argc, char *argv[]) {
    read_config();

    g_mutex_init(&app_state.lock);
    app_state.current_video = FALSE;
    snprintf(app_state.overlay_text, sizeof(app_state.overlay_text), "Starting stream...");

    gst_init(&argc, &argv);
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    app_state.loop = g_main_loop_new(NULL, FALSE);
    app_state.server = gst_rtsp_server_new();
    gst_rtsp_server_set_service(app_state.server, g_strdup_printf("%d", RTSP_PORT));

    GstRTSPMountPoints *mounts = gst_rtsp_server_get_mount_points(app_state.server);
    GstRTSPMediaFactory *factory = gst_rtsp_media_factory_new();

    gst_rtsp_media_factory_set_launch(factory,
        "( input-selector name=main_selector ! "
        "videoconvert ! "
        "textoverlay name=text_overlay font-desc=\"Sans, 24\" valignment=top halignment=left shaded-background=true ! "
        "videoscale ! video/x-raw,width=1280,height=720 ! "
        "x264enc tune=zerolatency speed-preset=ultrafast bitrate=2000 ! "
        "rtph264pay name=pay0 pt=96 config-interval=1 )");

    gst_rtsp_media_factory_set_shared(factory, TRUE);
    g_signal_connect(factory, "media-configure", G_CALLBACK(media_configure), NULL);
    gst_rtsp_mount_points_add_factory(mounts, "/stream", factory);
    g_object_unref(mounts);

    if (!gst_rtsp_server_attach(app_state.server, NULL)) {
        g_printerr("[Error] Failed to attach server\n");
        return EXIT_FAILURE;
    }

    g_print("[RTSP Server] Stream ready at rtsp://127.0.0.1:%d/stream\n", RTSP_PORT);
    pthread_create(&app_state.logger_thread, NULL, logger_thread_func, NULL);

    g_timeout_add_seconds(app_state.switch_interval, switch_video, NULL);
    g_main_loop_run(app_state.loop);

    // Cleanup
    pthread_cancel(app_state.logger_thread);
    pthread_join(app_state.logger_thread, NULL);
    g_free(app_state.video1);
    g_free(app_state.video2);
    gst_object_unref(app_state.server);
    if (app_state.selector) gst_object_unref(app_state.selector);
    g_main_loop_unref(app_state.loop);
    g_mutex_clear(&app_state.lock);

    return EXIT_SUCCESS;
}
