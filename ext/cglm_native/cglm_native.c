#include "cglm_native.h"

VALUE mCGLM;
VALUE eCGLMError;
VALUE cVec2;
VALUE cVec3;
VALUE cVec4;
VALUE cMat2;
VALUE cMat3;
VALUE cMat4;
VALUE cQuat;

#define CGLM_DEFINE_TYPE(name, struct_type)                                  \
  static size_t name##_memsize(const void *ptr) {                            \
    (void)ptr;                                                               \
    return sizeof(struct_type);                                              \
  }                                                                          \
  const rb_data_type_t name = {                                              \
    #name,                                                                   \
    { NULL, RUBY_DEFAULT_FREE, name##_memsize, },                            \
    0, 0, RUBY_TYPED_FREE_IMMEDIATELY,                                       \
  }

CGLM_DEFINE_TYPE(cglm_vec2_type, cglm_vec2_t);
CGLM_DEFINE_TYPE(cglm_vec3_type, cglm_vec3_t);
CGLM_DEFINE_TYPE(cglm_vec4_type, cglm_vec4_t);
CGLM_DEFINE_TYPE(cglm_mat2_type, cglm_mat2_t);
CGLM_DEFINE_TYPE(cglm_mat3_type, cglm_mat3_t);
CGLM_DEFINE_TYPE(cglm_mat4_type, cglm_mat4_t);
CGLM_DEFINE_TYPE(cglm_quat_type, cglm_quat_t);

float
cglm_num_to_float(VALUE value, const char *what)
{
  if (!RB_FLOAT_TYPE_P(value) && !RB_INTEGER_TYPE_P(value) &&
      !rb_obj_is_kind_of(value, rb_cNumeric)) {
    rb_raise(rb_eTypeError, "%s must be a number, got %s", what, rb_obj_classname(value));
  }
  return (float)NUM2DBL(value);
}

VALUE
cglm_float_value(float value)
{
  return rb_float_new((double)value);
}

VALUE
cglm_bytes(const void *data, size_t bytes)
{
  return rb_str_new((const char *)data, (long)bytes);
}

VALUE
cglm_write_into(VALUE buffer, const void *data, size_t bytes, VALUE offset_value)
{
  Check_Type(buffer, T_STRING);

  long offset = NIL_P(offset_value) ? 0 : NUM2LONG(offset_value);
  if (offset < 0) {
    rb_raise(rb_eIndexError, "offset must be non-negative");
  }
  if ((size_t)offset > (size_t)LONG_MAX - bytes) {
    rb_raise(rb_eIndexError, "offset is too large");
  }

  rb_str_modify(buffer);

  if ((size_t)(offset + (long)bytes) > (size_t)RSTRING_LEN(buffer)) {
    rb_raise(rb_eIndexError, "buffer of %ld bytes is too small for %zu bytes at offset %ld",
             RSTRING_LEN(buffer), bytes, offset);
  }

  memcpy(RSTRING_PTR(buffer) + offset, data, bytes);
  return buffer;
}

VALUE
cglm_hash_floats(const float *values, int count)
{
  VALUE ary = rb_ary_new_capa(count);
  for (int i = 0; i < count; i++) {
    rb_ary_push(ary, rb_float_new((double)values[i]));
  }
  return rb_hash(ary);
}

VALUE
cglm_inspect_values(const char *name, const float *values, int count)
{
  char num[64];
  VALUE out = rb_str_new_cstr("#<");
  rb_str_cat_cstr(out, name);
  rb_str_cat_cstr(out, " [");
  for (int i = 0; i < count; i++) {
    if (i > 0) {
      rb_str_cat_cstr(out, ", ");
    }
    snprintf(num, sizeof(num), "%.9g", (double)values[i]);
    rb_str_cat_cstr(out, num);
  }
  rb_str_cat_cstr(out, "]>");
  return out;
}

int
cglm_floats_equal(const float *a, const float *b, int count)
{
  for (int i = 0; i < count; i++) {
    if (a[i] != b[i]) {
      return 0;
    }
  }
  return 1;
}

void
Init_cglm_native(void)
{
  mCGLM = rb_define_module("CGLM");
  eCGLMError = rb_define_class_under(mCGLM, "Error", rb_eStandardError);

  cglm_init_vec();
  cglm_init_mat();
  cglm_init_quat();
}
