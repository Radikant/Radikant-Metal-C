#include "dimensions.h"
#include <math.h>

simd_float4x4 dim_mat4_identity(void) {
  return simd_matrix(simd_make_float4(1, 0, 0, 0), simd_make_float4(0, 1, 0, 0),
                     simd_make_float4(0, 0, 1, 0),
                     simd_make_float4(0, 0, 0, 1));
}

simd_float4x4 dim_mat4_ortho(float left, float right, float bottom, float top,
                             float nearZ, float farZ) {
  return simd_matrix(simd_make_float4(2.0f / (right - left), 0.0f, 0.0f, 0.0f),
                     simd_make_float4(0.0f, 2.0f / (top - bottom), 0.0f, 0.0f),
                     simd_make_float4(0.0f, 0.0f, 1.0f / (farZ - nearZ), 0.0f),
                     simd_make_float4(-(right + left) / (right - left),
                                      -(top + bottom) / (top - bottom),
                                      -nearZ / (farZ - nearZ), 1.0f));
}

simd_float4x4 dim_mat4_perspective(float fovy, float aspect, float nearZ,
                                   float farZ) {
  float f = 1.0f / tanf(fovy * 0.5f);
  return simd_matrix(
      simd_make_float4(f / aspect, 0.0f, 0.0f, 0.0f),
      simd_make_float4(0.0f, f, 0.0f, 0.0f),
      simd_make_float4(0.0f, 0.0f, farZ / (farZ - nearZ), 1.0f),
      simd_make_float4(0.0f, 0.0f, -(farZ * nearZ) / (farZ - nearZ), 0.0f));
}

simd_float4x4 dim_mat4_translate(float x, float y, float z) {
  return simd_matrix(simd_make_float4(1.0f, 0.0f, 0.0f, 0.0f),
                     simd_make_float4(0.0f, 1.0f, 0.0f, 0.0f),
                     simd_make_float4(0.0f, 0.0f, 1.0f, 0.0f),
                     simd_make_float4(x, y, z, 1.0f));
}

simd_float4x4 dim_mat4_rotate_x(float angle) {
  float c = cosf(angle);
  float s = sinf(angle);
  return simd_matrix(simd_make_float4(1.0f, 0.0f, 0.0f, 0.0f),
                     simd_make_float4(0.0f, c, -s, 0.0f),
                     simd_make_float4(0.0f, s, c, 0.0f),
                     simd_make_float4(0.0f, 0.0f, 0.0f, 1.0f));
}

simd_float4x4 dim_mat4_rotate_y(float angle) {
  float c = cosf(angle);
  float s = sinf(angle);
  return simd_matrix(simd_make_float4(c, 0.0f, s, 0.0f),
                     simd_make_float4(0.0f, 1.0f, 0.0f, 0.0f),
                     simd_make_float4(-s, 0.0f, c, 0.0f),
                     simd_make_float4(0.0f, 0.0f, 0.0f, 1.0f));
}

simd_float4x4 dim_mat4_rotate_z(float angle) {
  float c = cosf(angle);
  float s = sinf(angle);
  return simd_matrix(simd_make_float4(c, s, 0.0f, 0.0f),
                     simd_make_float4(-s, c, 0.0f, 0.0f),
                     simd_make_float4(0.0f, 0.0f, 1.0f, 0.0f),
                     simd_make_float4(0.0f, 0.0f, 0.0f, 1.0f));
}

simd_float4x4 dim_mat4_mul(simd_float4x4 a, simd_float4x4 b) {
  return simd_mul(a, b);
}
