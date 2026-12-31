#ifndef CGLM_NATIVE_H
#define CGLM_NATIVE_H

#include <ruby.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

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

static inline cglm_vec2_t *get_vec2(VALUE obj) {
  if (!rb_obj_is_kind_of(obj, cVec2)) {
    rb_raise(rb_eTypeError, "expected CGLM::Vec2, got %s", rb_obj_classname(obj));
  }
  cglm_vec2_t *ptr;
  TypedData_Get_Struct(obj, cglm_vec2_t, &cglm_vec2_type, ptr);
  return ptr;
}

static inline cglm_vec3_t *get_vec3(VALUE obj) {
  if (!rb_obj_is_kind_of(obj, cVec3)) {
    rb_raise(rb_eTypeError, "expected CGLM::Vec3, got %s", rb_obj_classname(obj));
  }
  cglm_vec3_t *ptr;
  TypedData_Get_Struct(obj, cglm_vec3_t, &cglm_vec3_type, ptr);
  return ptr;
}

static inline cglm_vec4_t *get_vec4(VALUE obj) {
  if (!rb_obj_is_kind_of(obj, cVec4)) {
    rb_raise(rb_eTypeError, "expected CGLM::Vec4, got %s", rb_obj_classname(obj));
  }
  cglm_vec4_t *ptr;
  TypedData_Get_Struct(obj, cglm_vec4_t, &cglm_vec4_type, ptr);
  return ptr;
}

static inline cglm_mat2_t *get_mat2(VALUE obj) {
  if (!rb_obj_is_kind_of(obj, cMat2)) {
    rb_raise(rb_eTypeError, "expected CGLM::Mat2, got %s", rb_obj_classname(obj));
  }
  cglm_mat2_t *ptr;
  TypedData_Get_Struct(obj, cglm_mat2_t, &cglm_mat2_type, ptr);
  return ptr;
}

static inline cglm_mat3_t *get_mat3(VALUE obj) {
  if (!rb_obj_is_kind_of(obj, cMat3)) {
    rb_raise(rb_eTypeError, "expected CGLM::Mat3, got %s", rb_obj_classname(obj));
  }
  cglm_mat3_t *ptr;
  TypedData_Get_Struct(obj, cglm_mat3_t, &cglm_mat3_type, ptr);
  return ptr;
}

static inline cglm_mat4_t *get_mat4(VALUE obj) {
  if (!rb_obj_is_kind_of(obj, cMat4)) {
    rb_raise(rb_eTypeError, "expected CGLM::Mat4, got %s", rb_obj_classname(obj));
  }
  cglm_mat4_t *ptr;
  TypedData_Get_Struct(obj, cglm_mat4_t, &cglm_mat4_type, ptr);
  return ptr;
}

static inline cglm_quat_t *get_quat(VALUE obj) {
  if (!rb_obj_is_kind_of(obj, cQuat)) {
    rb_raise(rb_eTypeError, "expected CGLM::Quat, got %s", rb_obj_classname(obj));
  }
  cglm_quat_t *ptr;
  TypedData_Get_Struct(obj, cglm_quat_t, &cglm_quat_type, ptr);
  return ptr;
}

float cglm_num_to_float(VALUE value, const char *what);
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
