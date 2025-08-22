#include <gst/rtsp-server/rtsp-server.h>
#include<gst/gst.h>
#include <glib.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include "readconf.h"
#define RTSP_PORT 8554

typedef struct {
    gchar *stream1;
    gchar *stream2;
    gint switch_interval;
    GMutex lock;
    GstElement *selector;
    gboolean current_video;
    GMainLoop *loop;
    GstRTSPServer *server;
    pthread_t logger_thread;
} AppState;

AppState app_state = {0};

// Logger thread function
void *logger_thread_func(void *arg) {
    while (TRUE) {
        g_mutex_lock(&app_state.lock);
        g_print("[Logger] Streaming: %s\n", app_state.current_video ? app_state.stream2 : app_state.stream1);
        g_mutex_unlock(&app_state.lock);
        sleep(5);
    }
    return NULL;
}

// Graceful exit
static void handle_signal(int sig) {
    g_print("\n[Signal] Shutting down...\n");
    g_main_loop_quit(app_state.loop);
}

// Periodic switch of video input
static gboolean switch_video(gpointer data) {
    g_mutex_lock(&app_state.lock);
    if (app_state.selector) {
        const gchar *pad_name = app_state.current_video ? "sink_0" : "sink_1";
        GstPad *pad = gst_element_get_static_pad(app_state.selector, pad_name);
        if (pad) {
            g_object_set(app_state.selector, "active-pad", pad, NULL);
            g_print("[Switcher] Switched to: %s\n", app_state.current_video ? "stream2" : "stream1");
            app_state.current_video = !app_state.current_video;
            gst_object_unref(pad);
        }
    }
    g_mutex_unlock(&app_state.lock);
    return G_SOURCE_CONTINUE;
}

// When decodebin adds a pad
static void on_pad_added(GstElement *src, GstPad *new_pad, gpointer data) {
    GstElement *queue = GST_ELEMENT(data);
    GstPad *sink_pad = gst_element_get_static_pad(queue, "sink");
    if (gst_pad_link(new_pad, sink_pad) != GST_PAD_LINK_OK) {
        g_printerr("[Error] Pad link failed\n");
    }
    gst_object_unref(sink_pad);
}

// Callback when media is prepared
static void media_configure(GstRTSPMediaFactory *factory, GstRTSPMedia *media, gpointer user_data) {
    GstElement *pipeline = gst_rtsp_media_get_element(media);
    g_mutex_lock(&app_state.lock);

    app_state.selector = gst_bin_get_by_name(GST_BIN(pipeline), "main_selector");
    if (!app_state.selector) {
        g_printerr("[Error] Could not find input-selector\n");
        g_mutex_unlock(&app_state.lock);
        gst_object_unref(pipeline);
        return;
    }

    // Create and configure stream1 (RTSP input)
    GstElement *stream1 = gst_element_factory_make("uridecodebin", "src1");
    GstElement *queue1 = gst_element_factory_make("queue", "queue1");
    GstElement *convert1 = gst_element_factory_make("videoconvert", "convert1");

    // Create and configure stream2 (RTSP input)
    GstElement *stream2 = gst_element_factory_make("uridecodebin", "src2");
    GstElement *queue2 = gst_element_factory_make("queue", "queue2");
    GstElement *convert2 = gst_element_factory_make("videoconvert", "convert2");

    if (!stream1 || !queue1 || !convert1 || !stream2 || !queue2 || !convert2) {
        g_printerr("[Error] Element creation failed\n");
        g_mutex_unlock(&app_state.lock);
        gst_object_unref(pipeline);
        return;
    }

    gchar *uri1 = g_strdup_printf("%s", app_state.stream1);  // RTSP stream 1
    gchar *uri2 = g_strdup_printf("%s", app_state.stream2);  // RTSP stream 2
    g_object_set(stream1, "uri", uri1, NULL);
    g_object_set(stream2, "uri", uri2, NULL);
    g_free(uri1);
    g_free(uri2);

    gst_bin_add_many(GST_BIN(pipeline),
                     stream1, queue1, convert1,
                     stream2, queue2, convert2, NULL);

    g_signal_connect(stream1, "pad-added", G_CALLBACK(on_pad_added), queue1);
    g_signal_connect(stream2, "pad-added", G_CALLBACK(on_pad_added), queue2);

    gst_element_link_many(queue1, convert1, NULL);
    gst_element_link_many(queue2, convert2, NULL);

    GstPad *src1 = gst_element_get_static_pad(convert1, "src");
    GstPad *sink0 = gst_element_request_pad_simple(app_state.selector, "sink_%u");
    gst_pad_link(src1, sink0);
    gst_object_unref(src1);
    gst_object_unref(sink0);

    GstPad *src2 = gst_element_get_static_pad(convert2, "src");
    GstPad *sink1 = gst_element_request_pad_simple(app_state.selector, "sink_%u");
    gst_pad_link(src2, sink1);
    gst_object_unref(src2);
    gst_object_unref(sink1);

    GstPad *active = gst_element_get_static_pad(app_state.selector, "sink_0");
    g_object_set(app_state.selector, "active-pad", active, NULL);
    gst_object_unref(active);

    g_mutex_unlock(&app_state.lock);
    gst_object_unref(pipeline);
}

// Main runner
int runner(int argc, const char *argv[]) {
    if (argc < 3 || argc > 4) {
        g_printerr("Usage: %s <rtsp_stream1> <rtsp_stream2> [switch_interval_seconds]\n", argv[0]);
        return EXIT_FAILURE;
    }

    g_mutex_init(&app_state.lock);
    app_state.stream1 = g_strdup(argv[1]);
    app_state.stream2 = g_strdup(argv[2]);
    app_state.switch_interval = (argc == 4) ? atoi(argv[3]) : 10;
    if (app_state.switch_interval <= 0) app_state.switch_interval = 10;

    app_state.current_video = FALSE;

    gst_init(&argc, (char ***)&argv);
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    app_state.loop = g_main_loop_new(NULL, FALSE);
    app_state.server = gst_rtsp_server_new();
    gst_rtsp_server_set_service(app_state.server, g_strdup_printf("%d", RTSP_PORT));

    GstRTSPMountPoints *mounts = gst_rtsp_server_get_mount_points(app_state.server);
    GstRTSPMediaFactory *factory = gst_rtsp_media_factory_new();

    gst_rtsp_media_factory_set_launch(factory,
        "( input-selector name=main_selector ! "
        "videoconvert ! videoscale ! video/x-raw,width=1280,height=720 ! "
        "x264enc tune=zerolatency speed-preset=ultrafast bitrate=2000 ! "
        "rtph264pay name=pay0 pt=96 config-interval=1 )");

    gst_rtsp_media_factory_set_shared(factory, TRUE);
    g_signal_connect(factory, "media-configure", G_CALLBACK(media_configure), NULL);
    gst_rtsp_mount_points_add_factory(mounts, "/stream", factory);
    g_object_unref(mounts);

    if (!gst_rtsp_server_attach(app_state.server, NULL)) {
        g_printerr("[Error] Could not attach server\n");
        return EXIT_FAILURE;
    }

    g_print("RTSP stream available at rtsp://127.0.0.1:%d/stream\n", RTSP_PORT);
    g_print("Switching between streams every %d seconds\n", app_state.switch_interval);
    g_timeout_add_seconds(app_state.switch_interval, switch_video, NULL);
    pthread_create(&app_state.logger_thread, NULL, logger_thread_func, NULL);

    g_main_loop_run(app_state.loop);

    // Cleanup
    pthread_cancel(app_state.logger_thread);
    pthread_join(app_state.logger_thread, NULL);

    g_free(app_state.stream1);
    g_free(app_state.stream2);
    gst_object_unref(app_state.server);
    if (app_state.selector) gst_object_unref(app_state.selector);
    g_main_loop_unref(app_state.loop);
    g_mutex_clear(&app_state.lock);

    return EXIT_SUCCESS;
}


int myrun(){
    mainrun();
    return  1;

}
int main(int argc, const char *argv[]) {
    myrun();
    return runner(argc, argv);
}
