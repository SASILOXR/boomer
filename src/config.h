#pragma once

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

typedef struct {
  double min_scale;
  double scroll_speed;
  double drag_friction;
  double scale_friction;
} Config;

Config load_config(char *path);
int generate_deafult_config(char *path);
