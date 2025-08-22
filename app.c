#include <gst/gst.h>
#include <gst/rtsp-server/rtsp-server.h>
#include <glib.h>
#include <pthread.h>

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "ipdevice.h"


#define RTSP_PORT 8554
#define BUF_SIZEn 1282

typedef struct Node Node ;
struct Node {
   int node_id ;
   char *filename ;
   Node *next ;
};
typedef struct {
    gchar *video1;
    gchar *video2;
    GMutex lock;
    GstElement *selector;
    gboolean current_video; // FALSE = video1, TRUE = video2
    GMainLoop *loop;
    GstRTSPServer *server;
} AppState;

static AppState app_state  = {0};

static void handle_signal (int sig){
   
    FILE *file = NULL  ;
    int flag = 1 ;
    file  =fopen("logger.txt" ,  "a+");
    if(!file) {
        perror("error  open file");
        flag = -1;
    }
    char *server  =(char * ) malloc(sizeof(char) * BUF_SIZEn);
    
    if(flag ==  1){
        strcpy(server," shutting down server ");
        fprintf(file,"%s %s \n",server,app_state.video1 ) ;

        g_print("\n shutting down server  \n") ; 

        g_main_loop_quit(app_state.loop);
    }else {
        g_print("\n shutting down server  \n") ; 

        g_main_loop_quit(app_state.loop);
    }
}






