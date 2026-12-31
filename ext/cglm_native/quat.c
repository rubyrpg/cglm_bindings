#include "cglm_native.h"

static cglm_quat_t *quat_ptr(VALUE obj) { return get_quat(obj); }

static VALUE
quat_alloc(VALUE klass)
{
  cglm_quat_t *ptr;
  VALUE obj = TypedData_Make_Struct(klass, cglm_quat_t, &cglm_quat_type, ptr);
  glm_quat_identity(ptr->v);
  return obj;
}

static VALUE
quat_initialize(int argc, VALUE *argv, VALUE self)
{
  cglm_quat_t *p = quat_ptr(self);
  if (argc == 1) {
    if (rb_obj_is_kind_of(argv[0], cQuat)) {
      glm_quat_copy(quat_ptr(argv[0])->v, p->v);
      return self;
    }
    if (RB_TYPE_P(argv[0], T_ARRAY)) {
      VALUE ary = argv[0];
      if (RARRAY_LEN(ary) != 4) {
        rb_raise(rb_eArgError, "CGLM::Quat array must have 4 elements [x, y, z, w]");
      }
      for (int i = 0; i < 4; i++) {
        p->v[i] = cglm_num_to_float(RARRAY_AREF(ary, i), "quaternion component");
      }
      return self;
    }
    p->v[0] = cglm_num_to_float(argv[0], "x");
    p->v[1] = 0.0f;
    p->v[2] = 0.0f;
    p->v[3] = 1.0f;
    return self;
  }
  if (argc > 4) {
    rb_error_arity(argc, 0, 4);
  }
  p->v[0] = argc > 0 ? cglm_num_to_float(argv[0], "x") : 0.0f;
  p->v[1] = argc > 1 ? cglm_num_to_float(argv[1], "y") : 0.0f;
  p->v[2] = argc > 2 ? cglm_num_to_float(argv[2], "z") : 0.0f;
  p->v[3] = argc > 3 ? cglm_num_to_float(argv[3], "w") : 1.0f;
  return self;
}

static VALUE
quat_s_create(int argc, VALUE *argv, VALUE klass)
{
  return rb_class_new_instance(argc, argv, klass);
}

static VALUE
quat_s_identity(VALUE klass)
{
  return rb_class_new_instance(0, NULL, klass);
}

static VALUE
quat_s_from_xyzw(VALUE klass, VALUE x, VALUE y, VALUE z, VALUE w)
{
  VALUE argv[4] = { x, y, z, w };
  return rb_class_new_instance(4, argv, klass);
}

static VALUE
quat_s_from_axis_angle(VALUE klass, VALUE axis, VALUE angle)
{
  VALUE obj = rb_obj_alloc(klass);
  glm_quatv(quat_ptr(obj)->v, cglm_num_to_float(angle, "angle"), get_vec3(axis)->v);
  return obj;
}

static int
quat_arg_degrees(VALUE flag)
{
  if (NIL_P(flag)) return 0;
  if (RB_TYPE_P(flag, T_HASH)) {
    VALUE value = rb_hash_lookup2(flag, ID2SYM(rb_intern("degrees")), Qfalse);
    return RTEST(value);
  }
  return RTEST(flag);
}

static VALUE
quat_s_from_euler(int argc, VALUE *argv, VALUE klass)
{
  vec3 e;
  int use_degrees = 0;

  if (argc >= 1 && rb_obj_is_kind_of(argv[0], cVec3)) {
    if (argc > 2) {
      rb_raise(rb_eArgError, "expected (Vec3, degrees = false) or (x, y, z, degrees = false)");
    }
    glm_vec3_copy(get_vec3(argv[0])->v, e);
    if (argc == 2) use_degrees = quat_arg_degrees(argv[1]);
  } else {
    if (argc < 3 || argc > 4) {
      rb_raise(rb_eArgError, "expected (Vec3, degrees = false) or (x, y, z, degrees = false)");
    }
    e[0] = cglm_num_to_float(argv[0], "x");
    e[1] = cglm_num_to_float(argv[1], "y");
    e[2] = cglm_num_to_float(argv[2], "z");
    if (argc == 4) use_degrees = quat_arg_degrees(argv[3]);
  }

  if (use_degrees) {
    e[0] *= (float)(GLM_PI / 180.0);
    e[1] *= (float)(GLM_PI / 180.0);
    e[2] *= (float)(GLM_PI / 180.0);
  }
  VALUE obj = rb_obj_alloc(klass);
  glm_euler_xyz_quat(e, quat_ptr(obj)->v);
  return obj;
}

static VALUE
quat_s_from_basis(VALUE klass, VALUE x_axis, VALUE y_axis, VALUE z_axis)
{
  vec3 xa = { get_vec3(x_axis)->v[0], get_vec3(x_axis)->v[1], get_vec3(x_axis)->v[2] };
  vec3 ya = { get_vec3(y_axis)->v[0], get_vec3(y_axis)->v[1], get_vec3(y_axis)->v[2] };
  vec3 za = { get_vec3(z_axis)->v[0], get_vec3(z_axis)->v[1], get_vec3(z_axis)->v[2] };

  double m00 = xa[0], m10 = xa[1], m20 = xa[2];
  double m01 = ya[0], m11 = ya[1], m21 = ya[2];
  double m02 = za[0], m12 = za[1], m22 = za[2];
  double trace = m00 + m11 + m22;
  double w, x, y, z;

  if (trace > 0.0) {
    double s = sqrt(trace + 1.0) * 2.0;
    w = 0.25 * s;
    x = (m21 - m12) / s;
    y = (m02 - m20) / s;
    z = (m10 - m01) / s;
  } else if (m00 > m11 && m00 > m22) {
    double s = sqrt(1.0 + m00 - m11 - m22) * 2.0;
    w = (m21 - m12) / s;
    x = 0.25 * s;
    y = (m01 + m10) / s;
    z = (m02 + m20) / s;
  } else if (m11 > m22) {
    double s = sqrt(1.0 + m11 - m00 - m22) * 2.0;
    w = (m02 - m20) / s;
    x = (m01 + m10) / s;
    y = 0.25 * s;
    z = (m12 + m21) / s;
  } else {
    double s = sqrt(1.0 + m22 - m00 - m11) * 2.0;
    w = (m10 - m01) / s;
    x = (m02 + m20) / s;
    y = (m12 + m21) / s;
    z = 0.25 * s;
  }

  VALUE result = rb_obj_alloc(klass);
  cglm_quat_t *q = quat_ptr(result);
  q->v[0] = (float)x;
  q->v[1] = (float)y;
  q->v[2] = (float)z;
  q->v[3] = (float)w;
  glm_quat_normalize(q->v);
  return result;
}

static VALUE
quat_s_from_mat4(VALUE klass, VALUE mat)
{
  VALUE obj = rb_obj_alloc(klass);
  glm_mat4_quat(get_mat4(mat)->v, quat_ptr(obj)->v);
  return obj;
}

static VALUE
quat_s_from_mat3(VALUE klass, VALUE mat)
{
  VALUE obj = rb_obj_alloc(klass);
  glm_mat3_quat(get_mat3(mat)->v, quat_ptr(obj)->v);
  return obj;
}

static VALUE
quat_init_copy(VALUE self, VALUE orig)
{
  glm_quat_copy(quat_ptr(orig)->v, quat_ptr(self)->v);
  return self;
}

static VALUE quat_x(VALUE self) { return cglm_float_value(quat_ptr(self)->v[0]); }
static VALUE quat_y(VALUE self) { return cglm_float_value(quat_ptr(self)->v[1]); }
static VALUE quat_z(VALUE self) { return cglm_float_value(quat_ptr(self)->v[2]); }
static VALUE quat_w(VALUE self) { return cglm_float_value(quat_ptr(self)->v[3]); }

static VALUE
quat_set_x(VALUE self, VALUE value)
{
  quat_ptr(self)->v[0] = cglm_num_to_float(value, "x");
  return value;
}

static VALUE
quat_set_y(VALUE self, VALUE value)
{
  quat_ptr(self)->v[1] = cglm_num_to_float(value, "y");
  return value;
}

static VALUE
quat_set_z(VALUE self, VALUE value)
{
  quat_ptr(self)->v[2] = cglm_num_to_float(value, "z");
  return value;
}

static VALUE
quat_set_w(VALUE self, VALUE value)
{
  quat_ptr(self)->v[3] = cglm_num_to_float(value, "w");
  return value;
}

static VALUE
quat_get(int argc, VALUE *argv, VALUE self)
{
  rb_check_arity(argc, 1, 1);
  long index = NUM2LONG(argv[0]);
  if (index < 0) index += 4;
  if (index < 0 || index >= 4) {
    rb_raise(rb_eIndexError, "index %ld outside of CGLM::Quat", index);
  }
  return cglm_float_value(quat_ptr(self)->v[index]);
}

static VALUE
quat_set(int argc, VALUE *argv, VALUE self)
{
  rb_check_arity(argc, 2, 2);
  long index = NUM2LONG(argv[0]);
  if (index < 0) index += 4;
  if (index < 0 || index >= 4) {
    rb_raise(rb_eIndexError, "index %ld outside of CGLM::Quat", index);
  }
  quat_ptr(self)->v[index] = cglm_num_to_float(argv[1], "value");
  return argv[1];
}

static VALUE
quat_to_a(VALUE self)
{
  cglm_quat_t *q = quat_ptr(self);
  return rb_ary_new_from_args(4,
    cglm_float_value(q->v[0]),
    cglm_float_value(q->v[1]),
    cglm_float_value(q->v[2]),
    cglm_float_value(q->v[3]));
}

static VALUE
quat_to_bytes(VALUE self)
{
  return cglm_bytes(quat_ptr(self)->v, sizeof(versor));
}

static VALUE
quat_write_into(int argc, VALUE *argv, VALUE self)
{
  VALUE buffer, offset;
  rb_scan_args(argc, argv, "11", &buffer, &offset);
  return cglm_write_into(buffer, quat_ptr(self)->v, sizeof(versor), offset);
}

static VALUE
quat_equal(VALUE self, VALUE other)
{
  if (!rb_obj_is_kind_of(other, cQuat)) return Qfalse;
  return cglm_floats_equal(quat_ptr(self)->v, quat_ptr(other)->v, 4) ? Qtrue : Qfalse;
}

static VALUE
quat_hash(VALUE self) { return cglm_hash_floats(quat_ptr(self)->v, 4); }

static VALUE
quat_inspect(VALUE self)
{
  return cglm_inspect_values("CGLM::Quat", quat_ptr(self)->v, 4);
}

static VALUE
quat_mul(VALUE self, VALUE other)
{
  if (rb_obj_is_kind_of(other, cQuat)) {
    VALUE obj = rb_obj_alloc(rb_obj_class(self));
    glm_quat_mul(quat_ptr(self)->v, quat_ptr(other)->v, quat_ptr(obj)->v);
    return obj;
  }
  if (rb_obj_is_kind_of(other, cVec3)) {
    VALUE obj = rb_obj_alloc(cVec3);
    glm_quat_rotatev(quat_ptr(self)->v, get_vec3(other)->v, get_vec3(obj)->v);
    return obj;
  }
  rb_raise(rb_eTypeError, "CGLM::Quat can be multiplied by CGLM::Quat or CGLM::Vec3");
}

static VALUE
quat_rotate(VALUE self, VALUE vec)
{
  VALUE obj = rb_obj_alloc(cVec3);
  glm_quat_rotatev(quat_ptr(self)->v, get_vec3(vec)->v, get_vec3(obj)->v);
  return obj;
}

static VALUE
quat_rotate_bang(VALUE self, VALUE vec)
{
  cglm_vec3_t *v = get_vec3(vec);
  vec3 tmp;
  glm_quat_rotatev(quat_ptr(self)->v, v->v, tmp);
  glm_vec3_copy(tmp, v->v);
  return vec;
}

static VALUE
quat_conjugate(VALUE self)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_quat_conjugate(quat_ptr(self)->v, quat_ptr(obj)->v);
  return obj;
}

static VALUE
quat_conjugate_bang(VALUE self)
{
  cglm_quat_t tmp;
  glm_quat_conjugate(quat_ptr(self)->v, tmp.v);
  glm_quat_copy(tmp.v, quat_ptr(self)->v);
  return self;
}

static VALUE
quat_inverse(VALUE self)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_quat_inv(quat_ptr(self)->v, quat_ptr(obj)->v);
  return obj;
}

static VALUE
quat_invert_bang(VALUE self)
{
  cglm_quat_t tmp;
  glm_quat_inv(quat_ptr(self)->v, tmp.v);
  glm_quat_copy(tmp.v, quat_ptr(self)->v);
  return self;
}

static VALUE
quat_dot(VALUE self, VALUE other)
{
  return cglm_float_value(glm_quat_dot(quat_ptr(self)->v, quat_ptr(other)->v));
}

static VALUE
quat_length(VALUE self)
{
  return cglm_float_value(glm_quat_norm(quat_ptr(self)->v));
}

static VALUE
quat_length_squared(VALUE self)
{
  return cglm_float_value(glm_quat_dot(quat_ptr(self)->v, quat_ptr(self)->v));
}

static VALUE
quat_normalize(VALUE self)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_quat_normalize_to(quat_ptr(self)->v, quat_ptr(obj)->v);
  return obj;
}

static VALUE
quat_normalize_bang(VALUE self)
{
  glm_quat_normalize(quat_ptr(self)->v);
  return self;
}

static VALUE
quat_slerp(VALUE self, VALUE other, VALUE t)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_quat_slerp(quat_ptr(self)->v, quat_ptr(other)->v, cglm_num_to_float(t, "t"), quat_ptr(obj)->v);
  return obj;
}

static VALUE
quat_lerp(VALUE self, VALUE other, VALUE t)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_quat_lerp(quat_ptr(self)->v, quat_ptr(other)->v, cglm_num_to_float(t, "t"), quat_ptr(obj)->v);
  return obj;
}

static VALUE
quat_nlerp(VALUE self, VALUE other, VALUE t)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_quat_nlerp(quat_ptr(self)->v, quat_ptr(other)->v, cglm_num_to_float(t, "t"), quat_ptr(obj)->v);
  return obj;
}

static VALUE
quat_to_mat4(VALUE self)
{
  VALUE obj = rb_obj_alloc(cMat4);
  glm_quat_mat4(quat_ptr(self)->v, get_mat4(obj)->v);
  return obj;
}

static VALUE
quat_to_mat3(VALUE self)
{
  VALUE obj = rb_obj_alloc(cMat3);
  glm_quat_mat3(quat_ptr(self)->v, get_mat3(obj)->v);
  return obj;
}

static VALUE
quat_to_euler(VALUE self)
{
  /* Returns XYZ Euler angles in radians, matching glm_euler_xyz_quat. */
  cglm_mat4_t m;
  vec3 e;
  glm_quat_mat4(quat_ptr(self)->v, m.v);
  glm_euler_angles(m.v, e);
  VALUE obj = rb_obj_alloc(cVec3);
  glm_vec3_copy(e, get_vec3(obj)->v);
  return obj;
}

static VALUE
quat_basis(VALUE self)
{
  cglm_quat_t *q = quat_ptr(self);
  VALUE result = rb_ary_new_capa(3);
  for (int i = 0; i < 3; i++) {
    vec3 axis = {0.0f, 0.0f, 0.0f};
    axis[i] = 1.0f;
    VALUE v = rb_obj_alloc(cVec3);
    glm_quat_rotatev(q->v, axis, get_vec3(v)->v);
    rb_ary_push(result, v);
  }
  return result;
}

static VALUE
quat_same_rotation_full(int argc, VALUE *argv, VALUE self)
{
  VALUE other, tol_value;
  rb_scan_args(argc, argv, "11", &other, &tol_value);
  double tol = NIL_P(tol_value) ? 1e-4 : NUM2DBL(tol_value);
  double len_self = sqrt((double)glm_quat_dot(quat_ptr(self)->v, quat_ptr(self)->v));
  double len_other = sqrt((double)glm_quat_dot(quat_ptr(other)->v, quat_ptr(other)->v));
  if (len_self <= 0.0 || len_other <= 0.0) return Qfalse;
  double dot = (double)glm_quat_dot(quat_ptr(self)->v, quat_ptr(other)->v) / (len_self * len_other);
  return fabs(1.0 - fabs(dot)) <= tol ? Qtrue : Qfalse;
}

void
cglm_init_quat(void)
{
  cQuat = rb_define_class_under(mCGLM, "Quat", rb_cObject);

  rb_define_alloc_func(cQuat, quat_alloc);
  rb_define_method(cQuat, "initialize", quat_initialize, -1);
  rb_define_singleton_method(cQuat, "[]", quat_s_create, -1);
  rb_define_singleton_method(cQuat, "identity", quat_s_identity, 0);
  rb_define_singleton_method(cQuat, "from_xyzw", quat_s_from_xyzw, 4);
  rb_define_singleton_method(cQuat, "from_axis_angle", quat_s_from_axis_angle, 2);
  rb_define_singleton_method(cQuat, "from_euler", quat_s_from_euler, -1);
  rb_define_singleton_method(cQuat, "from_basis", quat_s_from_basis, 3);
  rb_define_singleton_method(cQuat, "from_mat4", quat_s_from_mat4, 1);
  rb_define_singleton_method(cQuat, "from_mat3", quat_s_from_mat3, 1);
  rb_define_method(cQuat, "initialize_copy", quat_init_copy, 1);
  rb_define_method(cQuat, "x", quat_x, 0);
  rb_define_method(cQuat, "y", quat_y, 0);
  rb_define_method(cQuat, "z", quat_z, 0);
  rb_define_method(cQuat, "w", quat_w, 0);
  rb_define_method(cQuat, "x=", quat_set_x, 1);
  rb_define_method(cQuat, "y=", quat_set_y, 1);
  rb_define_method(cQuat, "z=", quat_set_z, 1);
  rb_define_method(cQuat, "w=", quat_set_w, 1);
  rb_define_method(cQuat, "[]", quat_get, -1);
  rb_define_method(cQuat, "[]=", quat_set, -1);
  rb_define_method(cQuat, "to_a", quat_to_a, 0);
  rb_define_method(cQuat, "to_xyzw", quat_to_a, 0);
  rb_define_method(cQuat, "to_bytes", quat_to_bytes, 0);
  rb_define_method(cQuat, "write_into", quat_write_into, -1);
  rb_define_method(cQuat, "==", quat_equal, 1);
  rb_define_method(cQuat, "eql?", quat_equal, 1);
  rb_define_method(cQuat, "hash", quat_hash, 0);
  rb_define_method(cQuat, "inspect", quat_inspect, 0);
  rb_define_method(cQuat, "to_s", quat_inspect, 0);
  rb_define_method(cQuat, "*", quat_mul, 1);
  rb_define_method(cQuat, "rotate", quat_rotate, 1);
  rb_define_method(cQuat, "rotate!", quat_rotate_bang, 1);
  rb_define_alias(cQuat, "rotate_vector", "rotate");
  rb_define_method(cQuat, "conjugate", quat_conjugate, 0);
  rb_define_method(cQuat, "conjugate!", quat_conjugate_bang, 0);
  rb_define_method(cQuat, "inverse", quat_inverse, 0);
  rb_define_method(cQuat, "invert!", quat_invert_bang, 0);
  rb_define_method(cQuat, "dot", quat_dot, 1);
  rb_define_method(cQuat, "length", quat_length, 0);
  rb_define_method(cQuat, "magnitude", quat_length, 0);
  rb_define_method(cQuat, "length_squared", quat_length_squared, 0);
  rb_define_method(cQuat, "normalize", quat_normalize, 0);
  rb_define_method(cQuat, "normalize!", quat_normalize_bang, 0);
  rb_define_method(cQuat, "slerp", quat_slerp, 2);
  rb_define_method(cQuat, "lerp", quat_lerp, 2);
  rb_define_method(cQuat, "nlerp", quat_nlerp, 2);
  rb_define_method(cQuat, "to_mat4", quat_to_mat4, 0);
  rb_define_method(cQuat, "to_mat3", quat_to_mat3, 0);
  rb_define_method(cQuat, "to_euler", quat_to_euler, 0);
  rb_define_method(cQuat, "basis", quat_basis, 0);
  rb_define_method(cQuat, "same_rotation?", quat_same_rotation_full, -1);
}
