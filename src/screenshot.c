#include "screenshot.h"

// TODO: use mitshm mode get image

Screenshot newScreenshot(Display *display, Window window) {
  XWindowAttributes attributes;
  XGetWindowAttributes(display, window, &attributes);

  XImage *image = XGetImage(
    display, window,
    0, 0,
    attributes.width, attributes.height,
    AllPlanes,
    ZPixmap
  );

  Screenshot screenshot = {
    .image = image
  };
  return screenshot;
}

void destroyScreenshot(Screenshot screenshot, Display *display) {
  XDestroyImage(screenshot.image);
}
