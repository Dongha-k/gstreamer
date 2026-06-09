#include <gst/gst.h>
#include <unistd.h>
#include <stdio.h>
#include <pthread.h>
#include <stdbool.h>

#ifdef __APPLE__
#include <TargetConditionals.h>
#endif

bool isPipelineReleased;

void *
toggle_playback_task(void *data)
{
  GstElement *pipeline = (GstElement*)data;
  GstState state;
  GstState pending;
  GstClockTime timeout = 100 * GST_MSECOND;

  printf("%s start\n", __func__);

  while(!isPipelineReleased)
  {
    usleep(3000 * 1000); // wait_for 3sec
    if(gst_element_get_state(pipeline, &state, &pending, timeout) == GST_STATE_CHANGE_FAILURE)
      break;
    printf("GST_STATE value (%d)\n", state);
    if(state == GST_STATE_PLAYING)
    {
      gst_element_set_state (pipeline, GST_STATE_PAUSED);
      printf("GST_STATE PLAYING -> PAUSED\n");
    }
    else if(state == GST_STATE_PAUSED)
    {
      gst_element_set_state (pipeline, GST_STATE_PLAYING);
      printf("GST_STATE PAUSED -> PLAYING\n");
    }
    else
    {
      printf("GST_STATE Error - unexpected value(%d)\n", state);
    }
  }

  printf("%s end\n", __func__);
  return (void*) state;
}

int
tutorial_main (int argc, char *argv[])
{
  GstElement *pipeline;
  GstBus *bus;
  GstMessage *msg;

  /* Thread val */
  pthread_t pThread;
  int thrId;
  GstState gstState;

  /* Initialize GStreamer */
  gst_init (&argc, &argv);

  /* Build the pipeline */
  pipeline =
      gst_parse_launch
      ("playbin uri=https://gstreamer.freedesktop.org/data/media/sintel_trailer-480p.webm",
      NULL);

  isPipelineReleased = false;

  /* Start playing */
  gst_element_set_state (pipeline, GST_STATE_PLAYING);
  printf("GST_STATE INIT PLAYING\n");

  /* Create Thread */
  thrId = pthread_create(&pThread, NULL, toggle_playback_task, (void*)pipeline);
  if(thrId < 0)
  {
    perror("thread create error : ");
    exit(0);
  }

  /* Wait until error or EOS */
  bus = gst_element_get_bus (pipeline);
  msg =
      gst_bus_timed_pop_filtered (bus, GST_CLOCK_TIME_NONE,
      GST_MESSAGE_ERROR | GST_MESSAGE_EOS);

  /* See next tutorial for proper error message handling/parsing */
  if (GST_MESSAGE_TYPE (msg) == GST_MESSAGE_ERROR) {
    g_printerr ("An error occurred! Re-run with the GST_DEBUG=*:WARN "
        "environment variable set for more details.\n");
  }

  if(GST_MESSAGE_TYPE (msg) == GST_MESSAGE_EOS) {
    printf("EOS arrived! finish pipeline\n");
  }

  /* Wait until task return */
  isPipelineReleased = true;

  pthread_join(pThread, (void **)&gstState);
  printf("Task return : %d", gstState);
  usleep(5000 * 1000);

  /* Free resources */
  gst_message_unref (msg);
  gst_object_unref (bus);
  gst_element_set_state (pipeline, GST_STATE_NULL);
  gst_object_unref (pipeline);
  return 0;
}

int
main (int argc, char *argv[])
{
#if defined(__APPLE__) && TARGET_OS_MAC && !TARGET_OS_IPHONE
  return gst_macos_main ((GstMainFunc) tutorial_main, argc, argv, NULL);
#else
  return tutorial_main (argc, argv);
#endif
}

