#pragma once

#include <X11/Xlib.h>
#include <math.h>
#include <stdlib.h>

#include "config.h"
#include "la.h"

typedef struct {
  Vec2f curr;
  Vec2f prev;
  int drag;
} Mouse;

typedef struct {
  Vec2f position;
  Vec2f velocity;
  float scale;
  float delta_scale;
  Vec2f scale_pivot;
} Camera;

Vec2f world(Camera camera, Vec2f v);
void update(Camera *camera, Config config, float dt, Mouse mouse, XImage *image, Vec2f window_size);
