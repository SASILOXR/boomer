#include "navigation.h"

const float VELOCITY_THRESHOLD = 15.0f;

Vec2f world(Camera camera, Vec2f v) {
  return vec2f_divi_with_float(v, camera.scale); 
}

void update(Camera *camera, Config config, float dt, Mouse mouse, XImage *image, Vec2f window_size) {
  if (abs(camera->delta_scale) > 0.5) {
    Vec2f half = vec2f_mult_with_float(window_size, 0.5);

    Vec2f p0 = vec2f_divi_with_float(
      vec2f_sub(camera->scale_pivot, half),
      camera->scale
    );

    camera->scale = fmax(camera->scale + camera->delta_scale * dt, config.min_scale);

    Vec2f p1 = vec2f_divi_with_float(
      vec2f_sub(camera->scale_pivot, half),
      camera->scale
    );

    vec2f_add_to(&camera->position, vec2f_sub(p0, p1));

    camera->delta_scale -= camera->delta_scale * dt * config.scale_friction;
  } 

  if (!mouse.drag && vec2f_length(camera->velocity) > VELOCITY_THRESHOLD) {
    vec2f_add_to(&camera->position, vec2f_mult_with_float(camera->velocity, dt));
    vec2f_sub_to(&camera->velocity, vec2f_mult_with_float(camera->velocity, dt * config.drag_friction));
  }
}
