#ifndef CGLM_NATIVE_H
#define CGLM_NATIVE_H

#include <ruby.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Ruby's embedded TypedData payload is not guaranteed to be 16/32-byte
 * aligned. Keep CGLM's types unaligned and use its unaligned SIMD paths so
 * our values are safe wherever Ruby places them. */
#ifndef CGLM_ALL_UNALIGNED
#define CGLM_ALL_UNALIGNED
#endif

#include "cglm/cglm.h"

extern VALUE mCGLM;
extern VALUE eCGLMError;
extern VALUE cVec2;
extern VALUE cVec3;
extern VALUE cVec4;
extern VALUE cMat2;
extern VALUE cMat3;
extern VALUE cMat4;
extern VALUE cQuat;

extern const rb_data_type_t cglm_vec2_type;
extern const rb_data_type_t cglm_vec3_type;
extern const rb_data_type_t cglm_vec4_type;
extern const rb_data_type_t cglm_mat2_type;
extern const rb_data_type_t cglm_mat3_type;
extern const rb_data_type_t cglm_mat4_type;
extern const rb_data_type_t cglm_quat_type;

typedef struct {
  vec2 v;
} cglm_vec2_t;

typedef struct {
  vec3 v;
} cglm_vec3_t;

typedef struct {
  vec4 v;
} cglm_vec4_t;

typedef struct {
  mat2 v;
} cglm_mat2_t;

typedef struct {
  mat3 v;
} cglm_mat3_t;

typedef struct {
  mat4 v;
} cglm_mat4_t;

typedef struct {
  versor v;
} cglm_quat_t;

/* Fast inline type check for hot-path operands. Falls back to
 * rb_check_typeddata so wrong types still raise the standard TypeError. */
static inline int cglm_typed_p(VALUE obj, const rb_data_type_t *type) {
  return RB_TYPE_P(obj, RUBY_T_DATA) && RTYPEDDATA_P(obj) && RTYPEDDATA_TYPE(obj) == type;
}

static inline void *cglm_typed_data(VALUE obj, const rb_data_type_t *type) {
  if (RB_LIKELY(cglm_typed_p(obj, type))) {
    return RTYPEDDATA_GET_DATA(obj);
  }
  return rb_check_typeddata(obj, type);
}

static inline cglm_vec2_t *get_vec2(VALUE obj) {
  return (cglm_vec2_t *)cglm_typed_data(obj, &cglm_vec2_type);
}

static inline cglm_vec3_t *get_vec3(VALUE obj) {
  return (cglm_vec3_t *)cglm_typed_data(obj, &cglm_vec3_type);
}

static inline cglm_vec4_t *get_vec4(VALUE obj) {
  return (cglm_vec4_t *)cglm_typed_data(obj, &cglm_vec4_type);
}

static inline cglm_mat2_t *get_mat2(VALUE obj) {
  return (cglm_mat2_t *)cglm_typed_data(obj, &cglm_mat2_type);
}

static inline cglm_mat3_t *get_mat3(VALUE obj) {
  return (cglm_mat3_t *)cglm_typed_data(obj, &cglm_mat3_type);
}

static inline cglm_mat4_t *get_mat4(VALUE obj) {
  return (cglm_mat4_t *)cglm_typed_data(obj, &cglm_mat4_type);
}

static inline cglm_quat_t *get_quat(VALUE obj) {
  return (cglm_quat_t *)cglm_typed_data(obj, &cglm_quat_type);
}

/* Fast paths for the common Float/Fixnum cases; other Numerics go through
 * NUM2DBL, which also raises TypeError for non-numeric values. */
static inline float cglm_num_to_float(VALUE value) {
  if (RB_FLOAT_TYPE_P(value)) {
    return (float)RFLOAT_VALUE(value);
  }
  if (FIXNUM_P(value)) {
    return (float)FIX2LONG(value);
  }
  return (float)NUM2DBL(value);
}
VALUE cglm_float_value(float value);
VALUE cglm_bytes(const void *data, size_t bytes);
VALUE cglm_write_into(VALUE buffer, const void *data, size_t bytes, VALUE offset);
VALUE cglm_hash_floats(const float *values, int count);
VALUE cglm_inspect_values(const char *name, const float *values, int count);
int cglm_floats_equal(const float *a, const float *b, int count);

void cglm_init_vec(void);
void cglm_init_mat(void);
void cglm_init_quat(void);

#endif
