#include <gst/gst.h>
#include <stdio.h>

static GstElement *pipeline = NULL;

/*
builds and starts a GStreamer pipeline that:
- listens for RTP/H.264 on the given UDP port
- decodes using hardware decoder
- outputs directly to HDMI via KMS
returns 0 on success, -1 on failure
*/
int start_pipe(int port) {
    GError *err = NULL;
    char launch_str[512];

    snprintf(launch_str, sizeof(launch_str),
        "udpsrc port=%d caps=\"application/x-rtp,media=video,encoding-name=H264,payload=96\" "
        "! rtpjitterbuffer ! rtph264depay ! h264parse ! v4l2h264dec ! kmssink",
        port);

    pipeline = gst_parse_launch(launch_str, &err);
    if (err) {
        fprintf(stderr, "Pipeline creation failed: %s\n", err->message);
        g_error_free(err);
        return -1;
    }

    GstStateChangeReturn ret = gst_element_set_state(pipeline, GST_STATE_PLAYING);
    if (ret == GST_STATE_CHANGE_FAILURE) {
        fprintf(stderr, "Failed to start pipeline\n");
        gst_object_unref(pipeline);
        pipeline = NULL;
        return -1;
    }

    printf("Pipeline started on port %d\n", port);
    return 0;
}


void stop_pipe(void) {
    if (pipeline) {
        gst_element_set_state(pipeline, GST_STATE_NULL);
        gst_object_unref(pipeline);
        pipeline = NULL;
    }
}

/*
blocks until the stream errors out or ends (EOS), then tears down.
this is what makes the caller wait here while video is actively playing.
*/
void check_pipe(void) {
    if (!pipeline) return;

    GstBus *bus = gst_element_get_bus(pipeline);
    GstMessage *msg = gst_bus_timed_pop_filtered(
        bus, GST_CLOCK_TIME_NONE,
        GST_MESSAGE_ERROR | GST_MESSAGE_EOS);

    if (msg) {
        if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR) {
            GError *gerr;
            gchar *debug_info;
            gst_message_parse_error(msg, &gerr, &debug_info);
            fprintf(stderr, "Pipeline error: %s\n", gerr->message);
            g_clear_error(&gerr);
            g_free(debug_info);
        } else if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_EOS) {
            printf("Stream ended (EOS)\n");
        }
        gst_message_unref(msg);
    }

    gst_object_unref(bus);
    stop_pipe();
}