#pragma once

#include <X11/Xlib.h>
#include <X11/Xutil.h>

// const int IPC_PRIVATE = 0;
// const int IPC_CREAT = 512;
// const int IPC_RMID = 0;
typedef struct {
  XImage *image;
} Screenshot;

Screenshot newScreenshot(Display *display, Window window);
void destroyScreenshot(Screenshot screenshot, Display *display);
