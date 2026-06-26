#ifndef DIMENSIONS_H
#define DIMENSIONS_H

#include <simd/simd.h>

#ifdef __cplusplus
extern "C" {
#endif

// Returns a 4x4 identity matrix.
simd_float4x4 dim_mat4_identity(void);

// Creates an orthographic projection matrix.
// Maps [left, right] -> [-1, 1], [bottom, top] -> [-1, 1], [nearZ, farZ] -> [0, 1].
simd_float4x4 dim_mat4_ortho(float left, float right, float bottom, float top, float nearZ, float farZ);

// Creates a left-handed perspective projection matrix.
// Maps Z to [0, 1] for Metal.
simd_float4x4 dim_mat4_perspective(float fovy, float aspect, float nearZ, float farZ);

// Creates a translation matrix.
simd_float4x4 dim_mat4_translate(float x, float y, float z);

// Creates a rotation matrix around the X axis.
simd_float4x4 dim_mat4_rotate_x(float angle);

// Creates a rotation matrix around the Y axis.
simd_float4x4 dim_mat4_rotate_y(float angle);

// Creates a rotation matrix around the Z axis.
simd_float4x4 dim_mat4_rotate_z(float angle);

// Multiplies two matrices: res = a * b
simd_float4x4 dim_mat4_mul(simd_float4x4 a, simd_float4x4 b);

#ifdef __cplusplus
}
#endif

#endif // DIMENSIONS_H
