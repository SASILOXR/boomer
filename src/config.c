#include "config.h"

const Config default_config = {
  .min_scale = 0.01,
  .scroll_speed = 1.5,
  .drag_friction = 6.0,
  .scale_friction = 4.0
};

Config load_config(char *path) {
  Config result;
  char buffer[256];
  FILE *fp = fopen(path, "r");
  if (!fp) {
    printf("Load config got error\n");
    return result;
  }
  while (fgets(buffer, 255, fp)) {
    if (buffer[0] == '#' || buffer[0] == '\n') {
      continue;
    }

    char *key = strtok(buffer, "=");
    char *value = strtok(NULL, "=");

    char *endptr;
    if (strcmp(key, "min_scale") == 0) {
      result.min_scale = strtof(value, &endptr);
    } else if (strcmp(key, "scroll_speed") == 0) {
      result.scroll_speed = strtof(value, &endptr);
    } else if (strcmp(key, "drag_friction") == 0) {
      result.drag_friction = strtof(value, &endptr);
    } else if (strcmp(key, "scale_friction") == 0) {
      result.scale_friction = strtof(value, &endptr);
    } else {
      printf("Unknown config key %s\n", key);
    }
  }
  return result;
}

int generate_deafult_config(char *path) {
  FILE *fp = fopen(path, "w");
  if (fp) {
    fprintf(fp, "min_scale=%f\n", default_config.min_scale);
    fprintf(fp, "scroll_speed=%f\n", default_config.scroll_speed);
    fprintf(fp, "drag_friction=%f\n", default_config.drag_friction);
    fprintf(fp, "scale_friction=%f\n", default_config.scale_friction);
  }
  fclose(fp);
}
