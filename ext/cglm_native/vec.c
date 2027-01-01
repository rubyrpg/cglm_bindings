#include "cglm_native.h"

/* ------------------------------------------------------------------------- */
/* Vec2                                                                      */
/* ------------------------------------------------------------------------- */

static cglm_vec2_t *vec2_ptr(VALUE obj) { return get_vec2(obj); }

static VALUE
vec2_alloc(VALUE klass)
{
  cglm_vec2_t *ptr;
  VALUE obj = TypedData_Make_Struct(klass, cglm_vec2_t, &cglm_vec2_type, ptr);
  glm_vec2_zero(ptr->v);
  return obj;
}

static VALUE
vec2_initialize(int argc, VALUE *argv, VALUE self)
{
  cglm_vec2_t *p = vec2_ptr(self);
  if (argc == 1) {
    if (cglm_typed_p(argv[0], &cglm_vec2_type)) {
      glm_vec2_copy(vec2_ptr(argv[0])->v, p->v);
      return self;
    }
    if (RB_TYPE_P(argv[0], T_ARRAY)) {
      VALUE ary = argv[0];
      if (RARRAY_LEN(ary) != 2) {
        rb_raise(rb_eArgError, "CGLM::Vec2 array must have 2 elements");
      }
      p->v[0] = cglm_num_to_float(RARRAY_AREF(ary, 0));
      p->v[1] = cglm_num_to_float(RARRAY_AREF(ary, 1));
      return self;
    }
    p->v[0] = cglm_num_to_float(argv[0]);
    p->v[1] = 0.0f;
    return self;
  }
  if (argc > 2) {
    rb_error_arity(argc, 0, 2);
  }
  p->v[0] = argc > 0 ? cglm_num_to_float(argv[0]) : 0.0f;
  p->v[1] = argc > 1 ? cglm_num_to_float(argv[1]) : 0.0f;
  return self;
}

static VALUE
vec2_s_create(int argc, VALUE *argv, VALUE klass)
{
  return rb_class_new_instance(argc, argv, klass);
}

static VALUE
vec2_s_zero(VALUE klass)
{
  return rb_class_new_instance(0, NULL, klass);
}

static VALUE
vec2_s_one(VALUE klass)
{
  VALUE args[2] = { INT2FIX(1), INT2FIX(1) };
  return rb_class_new_instance(2, args, klass);
}

static VALUE
vec2_init_copy(VALUE self, VALUE orig)
{
  glm_vec2_copy(vec2_ptr(orig)->v, vec2_ptr(self)->v);
  return self;
}

static VALUE
vec2_x(VALUE self) { return cglm_float_value(vec2_ptr(self)->v[0]); }

static VALUE
vec2_y(VALUE self) { return cglm_float_value(vec2_ptr(self)->v[1]); }

static VALUE
vec2_set_x(VALUE self, VALUE value)
{
  vec2_ptr(self)->v[0] = cglm_num_to_float(value);
  return value;
}

static VALUE
vec2_set_y(VALUE self, VALUE value)
{
  vec2_ptr(self)->v[1] = cglm_num_to_float(value);
  return value;
}

static VALUE
vec2_get(int argc, VALUE *argv, VALUE self)
{
  rb_check_arity(argc, 1, 1);
  long index = NUM2LONG(argv[0]);
  if (index < 0) index += 2;
  if (index < 0 || index >= 2) {
    rb_raise(rb_eIndexError, "index %ld outside of CGLM::Vec2", index);
  }
  return cglm_float_value(vec2_ptr(self)->v[index]);
}

static VALUE
vec2_set(int argc, VALUE *argv, VALUE self)
{
  rb_check_arity(argc, 2, 2);
  long index = NUM2LONG(argv[0]);
  if (index < 0) index += 2;
  if (index < 0 || index >= 2) {
    rb_raise(rb_eIndexError, "index %ld outside of CGLM::Vec2", index);
  }
  vec2_ptr(self)->v[index] = cglm_num_to_float(argv[1]);
  return argv[1];
}

static VALUE
vec2_to_a(VALUE self)
{
  cglm_vec2_t *p = vec2_ptr(self);
  return rb_ary_new_from_args(2, cglm_float_value(p->v[0]), cglm_float_value(p->v[1]));
}

static VALUE
vec2_to_bytes(VALUE self)
{
  return cglm_bytes(vec2_ptr(self)->v, sizeof(vec2));
}

static VALUE
vec2_write_into(int argc, VALUE *argv, VALUE self)
{
  VALUE buffer, offset;
  rb_scan_args(argc, argv, "11", &buffer, &offset);
  return cglm_write_into(buffer, vec2_ptr(self)->v, sizeof(vec2), offset);
}

static VALUE
vec2_equal(VALUE self, VALUE other)
{
  if (!cglm_typed_p(other, &cglm_vec2_type)) return Qfalse;
  return cglm_floats_equal(vec2_ptr(self)->v, vec2_ptr(other)->v, 2) ? Qtrue : Qfalse;
}

static VALUE
vec2_hash(VALUE self)
{
  return cglm_hash_floats(vec2_ptr(self)->v, 2);
}

static VALUE
vec2_inspect(VALUE self)
{
  return cglm_inspect_values("CGLM::Vec2", vec2_ptr(self)->v, 2);
}

static VALUE
vec2_add(VALUE self, VALUE other)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec2_add(vec2_ptr(self)->v, vec2_ptr(other)->v, vec2_ptr(obj)->v);
  return obj;
}

static VALUE
vec2_sub(VALUE self, VALUE other)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec2_sub(vec2_ptr(self)->v, vec2_ptr(other)->v, vec2_ptr(obj)->v);
  return obj;
}

static VALUE
vec2_mul_vec(VALUE self, VALUE other)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec2_mul(vec2_ptr(self)->v, vec2_ptr(other)->v, vec2_ptr(obj)->v);
  return obj;
}

static VALUE
vec2_mul_scalar(VALUE self, VALUE scalar)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec2_scale(vec2_ptr(self)->v, cglm_num_to_float(scalar), vec2_ptr(obj)->v);
  return obj;
}

static VALUE
vec2_div_scalar(VALUE self, VALUE scalar)
{
  float s = cglm_num_to_float(scalar);
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec2_scale(vec2_ptr(self)->v, 1.0f / s, vec2_ptr(obj)->v);
  return obj;
}

static VALUE
vec2_negate(VALUE self)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec2_scale(vec2_ptr(self)->v, -1.0f, vec2_ptr(obj)->v);
  return obj;
}

static VALUE
vec2_add_bang(VALUE self, VALUE other)
{
  glm_vec2_add(vec2_ptr(self)->v, vec2_ptr(other)->v, vec2_ptr(self)->v);
  return self;
}

static VALUE
vec2_sub_bang(VALUE self, VALUE other)
{
  glm_vec2_sub(vec2_ptr(self)->v, vec2_ptr(other)->v, vec2_ptr(self)->v);
  return self;
}

static VALUE
vec2_mul_vec_bang(VALUE self, VALUE other)
{
  glm_vec2_mul(vec2_ptr(self)->v, vec2_ptr(other)->v, vec2_ptr(self)->v);
  return self;
}

static VALUE
vec2_scale_bang(VALUE self, VALUE scalar)
{
  glm_vec2_scale(vec2_ptr(self)->v, cglm_num_to_float(scalar), vec2_ptr(self)->v);
  return self;
}

static VALUE
vec2_dot(VALUE self, VALUE other)
{
  return cglm_float_value(glm_vec2_dot(vec2_ptr(self)->v, vec2_ptr(other)->v));
}

static VALUE
vec2_cross(VALUE self, VALUE other)
{
  return cglm_float_value(glm_vec2_cross(vec2_ptr(self)->v, vec2_ptr(other)->v));
}

static VALUE
vec2_length(VALUE self)
{
  return cglm_float_value(glm_vec2_norm(vec2_ptr(self)->v));
}

static VALUE
vec2_length_squared(VALUE self)
{
  return cglm_float_value(glm_vec2_norm2(vec2_ptr(self)->v));
}

static VALUE
vec2_normalize(VALUE self)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec2_normalize_to(vec2_ptr(self)->v, vec2_ptr(obj)->v);
  return obj;
}

static VALUE
vec2_normalize_bang(VALUE self)
{
  glm_vec2_normalize(vec2_ptr(self)->v);
  return self;
}

static VALUE
vec2_distance(VALUE self, VALUE other)
{
  return cglm_float_value(glm_vec2_distance(vec2_ptr(self)->v, vec2_ptr(other)->v));
}

static VALUE
vec2_distance_squared(VALUE self, VALUE other)
{
  return cglm_float_value(glm_vec2_distance2(vec2_ptr(self)->v, vec2_ptr(other)->v));
}

static VALUE
vec2_lerp(VALUE self, VALUE other, VALUE t)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec2_lerp(vec2_ptr(self)->v, vec2_ptr(other)->v, cglm_num_to_float(t), vec2_ptr(obj)->v);
  return obj;
}

/* ------------------------------------------------------------------------- */
/* Vec3                                                                      */
/* ------------------------------------------------------------------------- */

static cglm_vec3_t *vec3_ptr(VALUE obj) { return get_vec3(obj); }

static VALUE
vec3_alloc(VALUE klass)
{
  cglm_vec3_t *ptr;
  VALUE obj = TypedData_Make_Struct(klass, cglm_vec3_t, &cglm_vec3_type, ptr);
  glm_vec3_zero(ptr->v);
  return obj;
}

static VALUE
vec3_initialize(int argc, VALUE *argv, VALUE self)
{
  cglm_vec3_t *p = vec3_ptr(self);
  if (argc == 1) {
    if (cglm_typed_p(argv[0], &cglm_vec3_type)) {
      glm_vec3_copy(vec3_ptr(argv[0])->v, p->v);
      return self;
    }
    if (RB_TYPE_P(argv[0], T_ARRAY)) {
      VALUE ary = argv[0];
      if (RARRAY_LEN(ary) != 3) {
        rb_raise(rb_eArgError, "CGLM::Vec3 array must have 3 elements");
      }
      for (int i = 0; i < 3; i++) {
        p->v[i] = cglm_num_to_float(RARRAY_AREF(ary, i));
      }
      return self;
    }
    p->v[0] = cglm_num_to_float(argv[0]);
    p->v[1] = 0.0f;
    p->v[2] = 0.0f;
    return self;
  }
  if (argc > 3) {
    rb_error_arity(argc, 0, 3);
  }
  p->v[0] = argc > 0 ? cglm_num_to_float(argv[0]) : 0.0f;
  p->v[1] = argc > 1 ? cglm_num_to_float(argv[1]) : 0.0f;
  p->v[2] = argc > 2 ? cglm_num_to_float(argv[2]) : 0.0f;
  return self;
}

static VALUE
vec3_s_create(int argc, VALUE *argv, VALUE klass)
{
  return rb_class_new_instance(argc, argv, klass);
}

static VALUE
vec3_s_zero(VALUE klass)
{
  return rb_class_new_instance(0, NULL, klass);
}

static VALUE
vec3_s_one(VALUE klass)
{
  VALUE args[3] = { INT2FIX(1), INT2FIX(1), INT2FIX(1) };
  return rb_class_new_instance(3, args, klass);
}

static VALUE
vec3_init_copy(VALUE self, VALUE orig)
{
  glm_vec3_copy(vec3_ptr(orig)->v, vec3_ptr(self)->v);
  return self;
}

static VALUE
vec3_x(VALUE self) { return cglm_float_value(vec3_ptr(self)->v[0]); }

static VALUE
vec3_y(VALUE self) { return cglm_float_value(vec3_ptr(self)->v[1]); }

static VALUE
vec3_z(VALUE self) { return cglm_float_value(vec3_ptr(self)->v[2]); }

static VALUE
vec3_set_x(VALUE self, VALUE value)
{
  vec3_ptr(self)->v[0] = cglm_num_to_float(value);
  return value;
}

static VALUE
vec3_set_y(VALUE self, VALUE value)
{
  vec3_ptr(self)->v[1] = cglm_num_to_float(value);
  return value;
}

static VALUE
vec3_set_z(VALUE self, VALUE value)
{
  vec3_ptr(self)->v[2] = cglm_num_to_float(value);
  return value;
}

static VALUE
vec3_get(int argc, VALUE *argv, VALUE self)
{
  rb_check_arity(argc, 1, 1);
  long index = NUM2LONG(argv[0]);
  if (index < 0) index += 3;
  if (index < 0 || index >= 3) {
    rb_raise(rb_eIndexError, "index %ld outside of CGLM::Vec3", index);
  }
  return cglm_float_value(vec3_ptr(self)->v[index]);
}

static VALUE
vec3_set(int argc, VALUE *argv, VALUE self)
{
  rb_check_arity(argc, 2, 2);
  long index = NUM2LONG(argv[0]);
  if (index < 0) index += 3;
  if (index < 0 || index >= 3) {
    rb_raise(rb_eIndexError, "index %ld outside of CGLM::Vec3", index);
  }
  vec3_ptr(self)->v[index] = cglm_num_to_float(argv[1]);
  return argv[1];
}

static VALUE
vec3_to_a(VALUE self)
{
  cglm_vec3_t *p = vec3_ptr(self);
  return rb_ary_new_from_args(3,
    cglm_float_value(p->v[0]),
    cglm_float_value(p->v[1]),
    cglm_float_value(p->v[2]));
}

static VALUE
vec3_to_bytes(VALUE self)
{
  return cglm_bytes(vec3_ptr(self)->v, sizeof(vec3));
}

static VALUE
vec3_write_into(int argc, VALUE *argv, VALUE self)
{
  VALUE buffer, offset;
  rb_scan_args(argc, argv, "11", &buffer, &offset);
  return cglm_write_into(buffer, vec3_ptr(self)->v, sizeof(vec3), offset);
}

static VALUE
vec3_equal(VALUE self, VALUE other)
{
  if (!cglm_typed_p(other, &cglm_vec3_type)) return Qfalse;
  return cglm_floats_equal(vec3_ptr(self)->v, vec3_ptr(other)->v, 3) ? Qtrue : Qfalse;
}

static VALUE
vec3_hash(VALUE self)
{
  return cglm_hash_floats(vec3_ptr(self)->v, 3);
}

static VALUE
vec3_inspect(VALUE self)
{
  return cglm_inspect_values("CGLM::Vec3", vec3_ptr(self)->v, 3);
}

static VALUE
vec3_add(VALUE self, VALUE other)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec3_add(vec3_ptr(self)->v, vec3_ptr(other)->v, vec3_ptr(obj)->v);
  return obj;
}

static VALUE
vec3_sub(VALUE self, VALUE other)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec3_sub(vec3_ptr(self)->v, vec3_ptr(other)->v, vec3_ptr(obj)->v);
  return obj;
}

static VALUE
vec3_mul_vec(VALUE self, VALUE other)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec3_mul(vec3_ptr(self)->v, vec3_ptr(other)->v, vec3_ptr(obj)->v);
  return obj;
}

static VALUE
vec3_mul_scalar(VALUE self, VALUE scalar)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec3_scale(vec3_ptr(self)->v, cglm_num_to_float(scalar), vec3_ptr(obj)->v);
  return obj;
}

static VALUE
vec3_div_scalar(VALUE self, VALUE scalar)
{
  float s = cglm_num_to_float(scalar);
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec3_scale(vec3_ptr(self)->v, 1.0f / s, vec3_ptr(obj)->v);
  return obj;
}

static VALUE
vec3_negate(VALUE self)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec3_scale(vec3_ptr(self)->v, -1.0f, vec3_ptr(obj)->v);
  return obj;
}

static VALUE
vec3_add_bang(VALUE self, VALUE other)
{
  glm_vec3_add(vec3_ptr(self)->v, vec3_ptr(other)->v, vec3_ptr(self)->v);
  return self;
}

static VALUE
vec3_sub_bang(VALUE self, VALUE other)
{
  glm_vec3_sub(vec3_ptr(self)->v, vec3_ptr(other)->v, vec3_ptr(self)->v);
  return self;
}

static VALUE
vec3_mul_vec_bang(VALUE self, VALUE other)
{
  glm_vec3_mul(vec3_ptr(self)->v, vec3_ptr(other)->v, vec3_ptr(self)->v);
  return self;
}

static VALUE
vec3_scale_bang(VALUE self, VALUE scalar)
{
  glm_vec3_scale(vec3_ptr(self)->v, cglm_num_to_float(scalar), vec3_ptr(self)->v);
  return self;
}

static VALUE
vec3_dot(VALUE self, VALUE other)
{
  return cglm_float_value(glm_vec3_dot(vec3_ptr(self)->v, vec3_ptr(other)->v));
}

static VALUE
vec3_cross(VALUE self, VALUE other)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec3_cross(vec3_ptr(self)->v, vec3_ptr(other)->v, vec3_ptr(obj)->v);
  return obj;
}

static VALUE
vec3_length(VALUE self)
{
  return cglm_float_value(glm_vec3_norm(vec3_ptr(self)->v));
}

static VALUE
vec3_length_squared(VALUE self)
{
  return cglm_float_value(glm_vec3_norm2(vec3_ptr(self)->v));
}

static VALUE
vec3_normalize(VALUE self)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec3_normalize_to(vec3_ptr(self)->v, vec3_ptr(obj)->v);
  return obj;
}

static VALUE
vec3_normalize_bang(VALUE self)
{
  glm_vec3_normalize(vec3_ptr(self)->v);
  return self;
}

static VALUE
vec3_distance(VALUE self, VALUE other)
{
  return cglm_float_value(glm_vec3_distance(vec3_ptr(self)->v, vec3_ptr(other)->v));
}

static VALUE
vec3_distance_squared(VALUE self, VALUE other)
{
  return cglm_float_value(glm_vec3_distance2(vec3_ptr(self)->v, vec3_ptr(other)->v));
}

static VALUE
vec3_lerp(VALUE self, VALUE other, VALUE t)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec3_lerp(vec3_ptr(self)->v, vec3_ptr(other)->v, cglm_num_to_float(t), vec3_ptr(obj)->v);
  return obj;
}

/* ------------------------------------------------------------------------- */
/* Vec4                                                                      */
/* ------------------------------------------------------------------------- */

static cglm_vec4_t *vec4_ptr(VALUE obj) { return get_vec4(obj); }

static VALUE
vec4_alloc(VALUE klass)
{
  cglm_vec4_t *ptr;
  VALUE obj = TypedData_Make_Struct(klass, cglm_vec4_t, &cglm_vec4_type, ptr);
  glm_vec4_zero(ptr->v);
  return obj;
}

static VALUE
vec4_initialize(int argc, VALUE *argv, VALUE self)
{
  cglm_vec4_t *p = vec4_ptr(self);
  if (argc == 1) {
    if (cglm_typed_p(argv[0], &cglm_vec4_type)) {
      glm_vec4_copy(vec4_ptr(argv[0])->v, p->v);
      return self;
    }
    if (RB_TYPE_P(argv[0], T_ARRAY)) {
      VALUE ary = argv[0];
      if (RARRAY_LEN(ary) != 4) {
        rb_raise(rb_eArgError, "CGLM::Vec4 array must have 4 elements");
      }
      for (int i = 0; i < 4; i++) {
        p->v[i] = cglm_num_to_float(RARRAY_AREF(ary, i));
      }
      return self;
    }
    p->v[0] = cglm_num_to_float(argv[0]);
    p->v[1] = 0.0f;
    p->v[2] = 0.0f;
    p->v[3] = 0.0f;
    return self;
  }
  if (argc > 4) {
    rb_error_arity(argc, 0, 4);
  }
  p->v[0] = argc > 0 ? cglm_num_to_float(argv[0]) : 0.0f;
  p->v[1] = argc > 1 ? cglm_num_to_float(argv[1]) : 0.0f;
  p->v[2] = argc > 2 ? cglm_num_to_float(argv[2]) : 0.0f;
  p->v[3] = argc > 3 ? cglm_num_to_float(argv[3]) : 0.0f;
  return self;
}

static VALUE
vec4_s_create(int argc, VALUE *argv, VALUE klass)
{
  return rb_class_new_instance(argc, argv, klass);
}

static VALUE
vec4_s_zero(VALUE klass)
{
  return rb_class_new_instance(0, NULL, klass);
}

static VALUE
vec4_s_one(VALUE klass)
{
  VALUE args[4] = { INT2FIX(1), INT2FIX(1), INT2FIX(1), INT2FIX(1) };
  return rb_class_new_instance(4, args, klass);
}

static VALUE
vec4_init_copy(VALUE self, VALUE orig)
{
  glm_vec4_copy(vec4_ptr(orig)->v, vec4_ptr(self)->v);
  return self;
}

static VALUE
vec4_x(VALUE self) { return cglm_float_value(vec4_ptr(self)->v[0]); }

static VALUE
vec4_y(VALUE self) { return cglm_float_value(vec4_ptr(self)->v[1]); }

static VALUE
vec4_z(VALUE self) { return cglm_float_value(vec4_ptr(self)->v[2]); }

static VALUE
vec4_w(VALUE self) { return cglm_float_value(vec4_ptr(self)->v[3]); }

static VALUE
vec4_set_x(VALUE self, VALUE value)
{
  vec4_ptr(self)->v[0] = cglm_num_to_float(value);
  return value;
}

static VALUE
vec4_set_y(VALUE self, VALUE value)
{
  vec4_ptr(self)->v[1] = cglm_num_to_float(value);
  return value;
}

static VALUE
vec4_set_z(VALUE self, VALUE value)
{
  vec4_ptr(self)->v[2] = cglm_num_to_float(value);
  return value;
}

static VALUE
vec4_set_w(VALUE self, VALUE value)
{
  vec4_ptr(self)->v[3] = cglm_num_to_float(value);
  return value;
}

static VALUE
vec4_get(int argc, VALUE *argv, VALUE self)
{
  rb_check_arity(argc, 1, 1);
  long index = NUM2LONG(argv[0]);
  if (index < 0) index += 4;
  if (index < 0 || index >= 4) {
    rb_raise(rb_eIndexError, "index %ld outside of CGLM::Vec4", index);
  }
  return cglm_float_value(vec4_ptr(self)->v[index]);
}

static VALUE
vec4_set(int argc, VALUE *argv, VALUE self)
{
  rb_check_arity(argc, 2, 2);
  long index = NUM2LONG(argv[0]);
  if (index < 0) index += 4;
  if (index < 0 || index >= 4) {
    rb_raise(rb_eIndexError, "index %ld outside of CGLM::Vec4", index);
  }
  vec4_ptr(self)->v[index] = cglm_num_to_float(argv[1]);
  return argv[1];
}

static VALUE
vec4_to_a(VALUE self)
{
  cglm_vec4_t *p = vec4_ptr(self);
  return rb_ary_new_from_args(4,
    cglm_float_value(p->v[0]),
    cglm_float_value(p->v[1]),
    cglm_float_value(p->v[2]),
    cglm_float_value(p->v[3]));
}

static VALUE
vec4_to_bytes(VALUE self)
{
  return cglm_bytes(vec4_ptr(self)->v, sizeof(vec4));
}

static VALUE
vec4_write_into(int argc, VALUE *argv, VALUE self)
{
  VALUE buffer, offset;
  rb_scan_args(argc, argv, "11", &buffer, &offset);
  return cglm_write_into(buffer, vec4_ptr(self)->v, sizeof(vec4), offset);
}

static VALUE
vec4_equal(VALUE self, VALUE other)
{
  if (!cglm_typed_p(other, &cglm_vec4_type)) return Qfalse;
  return cglm_floats_equal(vec4_ptr(self)->v, vec4_ptr(other)->v, 4) ? Qtrue : Qfalse;
}

static VALUE
vec4_hash(VALUE self)
{
  return cglm_hash_floats(vec4_ptr(self)->v, 4);
}

static VALUE
vec4_inspect(VALUE self)
{
  return cglm_inspect_values("CGLM::Vec4", vec4_ptr(self)->v, 4);
}

static VALUE
vec4_add(VALUE self, VALUE other)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec4_add(vec4_ptr(self)->v, vec4_ptr(other)->v, vec4_ptr(obj)->v);
  return obj;
}

static VALUE
vec4_sub(VALUE self, VALUE other)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec4_sub(vec4_ptr(self)->v, vec4_ptr(other)->v, vec4_ptr(obj)->v);
  return obj;
}

static VALUE
vec4_mul_vec(VALUE self, VALUE other)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec4_mul(vec4_ptr(self)->v, vec4_ptr(other)->v, vec4_ptr(obj)->v);
  return obj;
}

static VALUE
vec4_mul_scalar(VALUE self, VALUE scalar)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec4_scale(vec4_ptr(self)->v, cglm_num_to_float(scalar), vec4_ptr(obj)->v);
  return obj;
}

static VALUE
vec4_div_scalar(VALUE self, VALUE scalar)
{
  float s = cglm_num_to_float(scalar);
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec4_scale(vec4_ptr(self)->v, 1.0f / s, vec4_ptr(obj)->v);
  return obj;
}

static VALUE
vec4_negate(VALUE self)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec4_scale(vec4_ptr(self)->v, -1.0f, vec4_ptr(obj)->v);
  return obj;
}

static VALUE
vec4_add_bang(VALUE self, VALUE other)
{
  glm_vec4_add(vec4_ptr(self)->v, vec4_ptr(other)->v, vec4_ptr(self)->v);
  return self;
}

static VALUE
vec4_sub_bang(VALUE self, VALUE other)
{
  glm_vec4_sub(vec4_ptr(self)->v, vec4_ptr(other)->v, vec4_ptr(self)->v);
  return self;
}

static VALUE
vec4_mul_vec_bang(VALUE self, VALUE other)
{
  glm_vec4_mul(vec4_ptr(self)->v, vec4_ptr(other)->v, vec4_ptr(self)->v);
  return self;
}

static VALUE
vec4_scale_bang(VALUE self, VALUE scalar)
{
  glm_vec4_scale(vec4_ptr(self)->v, cglm_num_to_float(scalar), vec4_ptr(self)->v);
  return self;
}

static VALUE
vec4_dot(VALUE self, VALUE other)
{
  return cglm_float_value(glm_vec4_dot(vec4_ptr(self)->v, vec4_ptr(other)->v));
}

static VALUE
vec4_length(VALUE self)
{
  return cglm_float_value(glm_vec4_norm(vec4_ptr(self)->v));
}

static VALUE
vec4_length_squared(VALUE self)
{
  return cglm_float_value(glm_vec4_norm2(vec4_ptr(self)->v));
}

static VALUE
vec4_normalize(VALUE self)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec4_normalize_to(vec4_ptr(self)->v, vec4_ptr(obj)->v);
  return obj;
}

static VALUE
vec4_normalize_bang(VALUE self)
{
  glm_vec4_normalize(vec4_ptr(self)->v);
  return self;
}

static VALUE
vec4_distance(VALUE self, VALUE other)
{
  return cglm_float_value(glm_vec4_distance(vec4_ptr(self)->v, vec4_ptr(other)->v));
}

static VALUE
vec4_distance_squared(VALUE self, VALUE other)
{
  return cglm_float_value(glm_vec4_distance2(vec4_ptr(self)->v, vec4_ptr(other)->v));
}

static VALUE
vec4_lerp(VALUE self, VALUE other, VALUE t)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_vec4_lerp(vec4_ptr(self)->v, vec4_ptr(other)->v, cglm_num_to_float(t), vec4_ptr(obj)->v);
  return obj;
}

/* ------------------------------------------------------------------------- */
/* Scalar coercion                                                           */
/* ------------------------------------------------------------------------- */

static VALUE cScalar;

typedef struct {
  float value;
} cglm_scalar_t;

static size_t
scalar_memsize(const void *ptr)
{
  (void)ptr;
  return sizeof(cglm_scalar_t);
}

static const rb_data_type_t cglm_scalar_type = {
  "cglm_scalar",
  { NULL, RUBY_DEFAULT_FREE, scalar_memsize, },
  0, 0, RUBY_TYPED_FREE_IMMEDIATELY,
};

static cglm_scalar_t *
scalar_ptr(VALUE obj)
{
  return (cglm_scalar_t *)cglm_typed_data(obj, &cglm_scalar_type);
}

static VALUE
scalar_alloc(VALUE klass)
{
  cglm_scalar_t *ptr;
  VALUE obj = TypedData_Make_Struct(klass, cglm_scalar_t, &cglm_scalar_type, ptr);
  ptr->value = 0.0f;
  return obj;
}

static VALUE
scalar_mul(VALUE self, VALUE other)
{
  VALUE scalar = cglm_float_value(scalar_ptr(self)->value);
  if (cglm_typed_p(other, &cglm_vec2_type)) return vec2_mul_scalar(other, scalar);
  if (cglm_typed_p(other, &cglm_vec3_type)) return vec3_mul_scalar(other, scalar);
  if (cglm_typed_p(other, &cglm_vec4_type)) return vec4_mul_scalar(other, scalar);
  rb_raise(rb_eTypeError, "CGLM::Scalar can only be multiplied by a CGLM vector");
}

static VALUE
scalar_unsupported(VALUE self, VALUE other)
{
  (void)self;
  (void)other;
  rb_raise(rb_eTypeError, "CGLM::Scalar only supports multiplication");
  return Qnil;
}

static VALUE
vec_coerce(VALUE self, VALUE other)
{
  if (!rb_obj_is_kind_of(other, rb_cNumeric)) {
    rb_raise(rb_eTypeError, "%s can't be coerced into %s",
             rb_obj_classname(self), rb_obj_classname(other));
  }
  VALUE scalar = scalar_alloc(cScalar);
  scalar_ptr(scalar)->value = cglm_num_to_float(other);
  return rb_assoc_new(scalar, self);
}

/* ------------------------------------------------------------------------- */
/* Registration                                                              */
/* ------------------------------------------------------------------------- */

#define DEFINE_VEC_COMMON(prefix, klass, alloc_fn)                         \
  rb_define_alloc_func(klass, alloc_fn);                                   \
  rb_define_method(klass, "initialize", prefix##_initialize, -1);          \
  rb_define_singleton_method(klass, "[]", prefix##_s_create, -1);          \
  rb_define_singleton_method(klass, "zero", prefix##_s_zero, 0);           \
  rb_define_singleton_method(klass, "one", prefix##_s_one, 0);             \
  rb_define_method(klass, "initialize_copy", prefix##_init_copy, 1);       \
  rb_define_method(klass, "to_a", prefix##_to_a, 0);                       \
  rb_define_method(klass, "to_bytes", prefix##_to_bytes, 0);               \
  rb_define_method(klass, "write_into", prefix##_write_into, -1);          \
  rb_define_method(klass, "==", prefix##_equal, 1);                        \
  rb_define_method(klass, "eql?", prefix##_equal, 1);                      \
  rb_define_method(klass, "hash", prefix##_hash, 0);                       \
  rb_define_method(klass, "inspect", prefix##_inspect, 0);                 \
  rb_define_method(klass, "to_s", prefix##_inspect, 0);                    \
  rb_define_method(klass, "+", prefix##_add, 1);                           \
  rb_define_method(klass, "-", prefix##_sub, 1);                           \
  rb_define_method(klass, "coerce", vec_coerce, 1);                        \
  rb_define_method(klass, "mul", prefix##_mul_vec, 1);                     \
  rb_define_method(klass, "mul!", prefix##_mul_vec_bang, 1);               \
  rb_define_method(klass, "add!", prefix##_add_bang, 1);                   \
  rb_define_method(klass, "sub!", prefix##_sub_bang, 1);                   \
  rb_define_method(klass, "scale!", prefix##_scale_bang, 1);               \
  rb_define_method(klass, "-@", prefix##_negate, 0);                       \
  rb_define_method(klass, "dot", prefix##_dot, 1);                         \
  rb_define_method(klass, "length", prefix##_length, 0);                   \
  rb_define_method(klass, "magnitude", prefix##_length, 0);                \
  rb_define_method(klass, "length_squared", prefix##_length_squared, 0);   \
  rb_define_method(klass, "magnitude_squared", prefix##_length_squared, 0);\
  rb_define_method(klass, "normalize", prefix##_normalize, 0);             \
  rb_define_method(klass, "normalize!", prefix##_normalize_bang, 0);       \
  rb_define_method(klass, "distance", prefix##_distance, 1);               \
  rb_define_method(klass, "distance_squared", prefix##_distance_squared, 1);\
  rb_define_method(klass, "lerp", prefix##_lerp, 2)

void
cglm_init_vec(void)
{
  cVec2 = rb_define_class_under(mCGLM, "Vec2", rb_cObject);
  cVec3 = rb_define_class_under(mCGLM, "Vec3", rb_cObject);
  cVec4 = rb_define_class_under(mCGLM, "Vec4", rb_cObject);

  cScalar = rb_define_class_under(mCGLM, "Scalar", rb_cObject);
  rb_define_alloc_func(cScalar, scalar_alloc);
  rb_define_method(cScalar, "*", scalar_mul, 1);
  rb_define_method(cScalar, "+", scalar_unsupported, 1);
  rb_define_method(cScalar, "-", scalar_unsupported, 1);
  rb_define_method(cScalar, "/", scalar_unsupported, 1);
  rb_define_method(cScalar, "**", scalar_unsupported, 1);

  DEFINE_VEC_COMMON(vec2, cVec2, vec2_alloc);
  rb_define_method(cVec2, "*", vec2_mul_scalar, 1);
  rb_define_method(cVec2, "/", vec2_div_scalar, 1);
  rb_define_method(cVec2, "cross", vec2_cross, 1);
  rb_define_method(cVec2, "x", vec2_x, 0);
  rb_define_method(cVec2, "y", vec2_y, 0);
  rb_define_method(cVec2, "x=", vec2_set_x, 1);
  rb_define_method(cVec2, "y=", vec2_set_y, 1);
  rb_define_method(cVec2, "[]", vec2_get, -1);
  rb_define_method(cVec2, "[]=", vec2_set, -1);

  DEFINE_VEC_COMMON(vec3, cVec3, vec3_alloc);
  rb_define_method(cVec3, "*", vec3_mul_scalar, 1);
  rb_define_method(cVec3, "/", vec3_div_scalar, 1);
  rb_define_method(cVec3, "cross", vec3_cross, 1);
  rb_define_method(cVec3, "x", vec3_x, 0);
  rb_define_method(cVec3, "y", vec3_y, 0);
  rb_define_method(cVec3, "z", vec3_z, 0);
  rb_define_method(cVec3, "x=", vec3_set_x, 1);
  rb_define_method(cVec3, "y=", vec3_set_y, 1);
  rb_define_method(cVec3, "z=", vec3_set_z, 1);
  rb_define_method(cVec3, "[]", vec3_get, -1);
  rb_define_method(cVec3, "[]=", vec3_set, -1);

  DEFINE_VEC_COMMON(vec4, cVec4, vec4_alloc);
  rb_define_method(cVec4, "*", vec4_mul_scalar, 1);
  rb_define_method(cVec4, "/", vec4_div_scalar, 1);
  rb_define_method(cVec4, "x", vec4_x, 0);
  rb_define_method(cVec4, "y", vec4_y, 0);
  rb_define_method(cVec4, "z", vec4_z, 0);
  rb_define_method(cVec4, "w", vec4_w, 0);
  rb_define_method(cVec4, "x=", vec4_set_x, 1);
  rb_define_method(cVec4, "y=", vec4_set_y, 1);
  rb_define_method(cVec4, "z=", vec4_set_z, 1);
  rb_define_method(cVec4, "w=", vec4_set_w, 1);
  rb_define_method(cVec4, "[]", vec4_get, -1);
  rb_define_method(cVec4, "[]=", vec4_set, -1);
}
