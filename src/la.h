#pragma once

#include <math.h>
#include <stdlib.h>

typedef struct {
  float f;
  float s;
} Vec2f;

Vec2f vec2f_mult_with_float(Vec2f v, float n);
Vec2f vec2f_divi_with_float(Vec2f v, float n);
Vec2f vec2f_mult(Vec2f a, Vec2f b);
Vec2f vec2f_divi(Vec2f a, Vec2f b);
Vec2f vec2f_add(Vec2f a, Vec2f b);
Vec2f vec2f_sub(Vec2f a, Vec2f b);
void vec2f_add_to(Vec2f *a, Vec2f b);
void vec2f_sub_to(Vec2f *a, Vec2f b);
float vec2f_length(Vec2f v);
void vec2f_normalize(Vec2f *v);
