#include "la.h"

Vec2f vec2f_mult_with_float(Vec2f v, float n) {
  Vec2f result;
  result.f = v.f * n;
  result.s = v.s * n;
  return result;
}

Vec2f vec2f_divi_with_float(Vec2f v, float n) {
  Vec2f result;
  result.f = v.f / n;
  result.s = v.s / n;
  return result;
}

Vec2f vec2f_mult(Vec2f a, Vec2f b) {
  Vec2f result;
  result.f = a.f * b.f;
  result.s = a.s * b.s;
  return result;
} 

Vec2f vec2f_divi(Vec2f a, Vec2f b) {
  Vec2f result;
  result.f = a.f / b.f;
  result.s = a.s / b.s;
  return result;
} 

Vec2f vec2f_add(Vec2f a, Vec2f b) {
  Vec2f result;
  result.f = a.f + b.f;
  result.s = a.s + b.s;
  return result;
} 

Vec2f vec2f_sub(Vec2f a, Vec2f b) {
  Vec2f result;
  result.f = a.f - b.f;
  result.s = a.s - b.s;
  return result;
} 

void vec2f_add_to(Vec2f *a, Vec2f b) {
  a->f = a->f + b.f;
  a->s = a->s + b.s;
}

void vec2f_sub_to(Vec2f *a, Vec2f b) {
  a->f = a->f - b.f;
  a->s = a->s - b.s;
}

float vec2f_length(Vec2f v) {
  return (sqrt(v.f * v.f + v.s * v.s));
}

void vec2f_normalize(Vec2f *v) {
  float len = vec2f_length(*v);
  if (len == 0) {
    v->f = 0;
    v->s = 0;
  } else {
    v->f = v->f / len;
    v->s = v->s / len;
  }
}
