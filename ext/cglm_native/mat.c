#include "cglm_native.h"

static void
mat_parse_array(VALUE ary, int n, float *raw, const char *klass_name)
{
  Check_Type(ary, T_ARRAY);
  long len = RARRAY_LEN(ary);

  if (len == n && n > 0 && RB_TYPE_P(RARRAY_AREF(ary, 0), T_ARRAY)) {
    for (int r = 0; r < n; r++) {
      VALUE row = RARRAY_AREF(ary, r);
      Check_Type(row, T_ARRAY);
      if (RARRAY_LEN(row) != n) {
        rb_raise(rb_eArgError, "%s row %d must have %d elements", klass_name, r, n);
      }
      for (int c = 0; c < n; c++) {
        raw[c * n + r] = cglm_num_to_float(RARRAY_AREF(row, c), "matrix element");
      }
    }
    return;
  }

  if (len == (long)n * n) {
    for (int r = 0; r < n; r++) {
      for (int c = 0; c < n; c++) {
        raw[c * n + r] = cglm_num_to_float(RARRAY_AREF(ary, r * n + c), "matrix element");
      }
    }
    return;
  }

  rb_raise(rb_eArgError,
           "%s expects %d rows of %d numbers or %d numbers in row-major order",
           klass_name, n, n, n * n);
}

static VALUE
mat_to_a_generic(const float *raw, int n)
{
  VALUE rows = rb_ary_new_capa(n);
  for (int r = 0; r < n; r++) {
    VALUE row = rb_ary_new_capa(n);
    for (int c = 0; c < n; c++) {
      rb_ary_push(row, cglm_float_value(raw[c * n + r]));
    }
    rb_ary_push(rows, row);
  }
  return rows;
}

static VALUE
mat_to_flat_a_generic(const float *raw, int n)
{
  VALUE ary = rb_ary_new_capa(n * n);
  for (int i = 0; i < n * n; i++) {
    rb_ary_push(ary, cglm_float_value(raw[i]));
  }
  return ary;
}

static VALUE
mat_inspect_generic(VALUE self, const float *raw, int n)
{
  VALUE out = rb_str_new_cstr("#<");
  rb_str_cat_cstr(out, rb_obj_classname(self));
  rb_str_cat_cstr(out, " ");
  rb_str_append(out, rb_inspect(mat_to_a_generic(raw, n)));
  rb_str_cat_cstr(out, ">");
  return out;
}

static VALUE
mat_get_index(float *raw, int n, VALUE rowv, VALUE colv)
{
  long row = NUM2LONG(rowv);
  long col = NUM2LONG(colv);
  if (row < 0) row += n;
  if (col < 0) col += n;
  if (row < 0 || row >= n || col < 0 || col >= n) {
    rb_raise(rb_eIndexError, "matrix index (%ld, %ld) outside %dx%d", row, col, n, n);
  }
  return cglm_float_value(raw[col * n + row]);
}

static VALUE
mat_set_index(float *raw, int n, VALUE rowv, VALUE colv, VALUE value)
{
  long row = NUM2LONG(rowv);
  long col = NUM2LONG(colv);
  if (row < 0) row += n;
  if (col < 0) col += n;
  if (row < 0 || row >= n || col < 0 || col >= n) {
    rb_raise(rb_eIndexError, "matrix index (%ld, %ld) outside %dx%d", row, col, n, n);
  }
  raw[col * n + row] = cglm_num_to_float(value, "matrix element");
  return value;
}

static VALUE
mat_s_create_generic(int argc, VALUE *argv, VALUE klass, int n, const char *klass_name)
{
  if (argc == 0 || argc == 1) {
    return rb_class_new_instance(argc, argv, klass);
  }

  if (argc == n) {
    int all_rows = 1;
    for (int i = 0; i < argc; i++) {
      if (!RB_TYPE_P(argv[i], T_ARRAY)) {
        all_rows = 0;
        break;
      }
    }
    if (all_rows) {
      VALUE rows = rb_ary_new_from_values(argc, argv);
      return rb_class_new_instance(1, &rows, klass);
    }
  }

  if (argc == n * n) {
    int all_numbers = 1;
    for (int i = 0; i < argc; i++) {
      if (RB_TYPE_P(argv[i], T_ARRAY)) {
        all_numbers = 0;
        break;
      }
    }
    if (all_numbers) {
      VALUE flat = rb_ary_new_from_values(argc, argv);
      return rb_class_new_instance(1, &flat, klass);
    }
  }

  rb_raise(rb_eArgError,
           "%s[] expects %d row arrays or %d row-major numbers",
           klass_name, n, n * n);
}

static void
read_vec3_coords(int argc, VALUE *argv, vec3 out, const char *what)
{
  if (argc == 1 && rb_obj_is_kind_of(argv[0], cVec3)) {
    glm_vec3_copy(get_vec3(argv[0])->v, out);
    return;
  }
  if (argc == 3) {
    for (int i = 0; i < 3; i++) {
      out[i] = cglm_num_to_float(argv[i], what);
    }
    return;
  }
  rb_raise(rb_eArgError, "expected a CGLM::Vec3 or 3 numbers for %s", what);
}

/* ------------------------------------------------------------------------- */
/* Mat2                                                                      */
/* ------------------------------------------------------------------------- */

static cglm_mat2_t *mat2_ptr(VALUE obj) { return get_mat2(obj); }

static VALUE
mat2_alloc(VALUE klass)
{
  cglm_mat2_t *ptr;
  VALUE obj = TypedData_Make_Struct(klass, cglm_mat2_t, &cglm_mat2_type, ptr);
  glm_mat2_identity(ptr->v);
  return obj;
}

static VALUE
mat2_initialize(int argc, VALUE *argv, VALUE self)
{
  cglm_mat2_t *p = mat2_ptr(self);
  if (argc == 0) return self;
  if (argc > 1) rb_error_arity(argc, 0, 1);
  if (rb_obj_is_kind_of(argv[0], cMat2)) {
    glm_mat2_copy(mat2_ptr(argv[0])->v, p->v);
    return self;
  }
  mat_parse_array(argv[0], 2, (float *)p->v, "CGLM::Mat2");
  return self;
}

static VALUE
mat2_s_create(int argc, VALUE *argv, VALUE klass)
{
  return mat_s_create_generic(argc, argv, klass, 2, "CGLM::Mat2");
}

static VALUE
mat2_s_identity(VALUE klass)
{
  VALUE obj = rb_obj_alloc(klass);
  glm_mat2_identity(get_mat2(obj)->v);
  return obj;
}

static VALUE
mat2_s_zero(VALUE klass)
{
  VALUE obj = rb_obj_alloc(klass);
  glm_mat2_zero(get_mat2(obj)->v);
  return obj;
}

static VALUE
mat2_s_multiply(int argc, VALUE *argv, VALUE klass)
{
  VALUE av, bv, outv;
  rb_scan_args(argc, argv, "21", &av, &bv, &outv);
  cglm_mat2_t *a = mat2_ptr(av);
  cglm_mat2_t *b = mat2_ptr(bv);
  VALUE out = NIL_P(outv) ? rb_obj_alloc(klass) : outv;
  cglm_mat2_t *o = mat2_ptr(out);
  glm_mat2_mul(a->v, b->v, o->v);
  return out;
}

static VALUE
mat2_init_copy(VALUE self, VALUE orig)
{
  glm_mat2_copy(mat2_ptr(orig)->v, mat2_ptr(self)->v);
  return self;
}

static VALUE
mat2_to_a(VALUE self) { return mat_to_a_generic((float *)mat2_ptr(self)->v, 2); }

static VALUE
mat2_to_flat_a(VALUE self) { return mat_to_flat_a_generic((float *)mat2_ptr(self)->v, 2); }

static VALUE
mat2_to_bytes(VALUE self) { return cglm_bytes(mat2_ptr(self)->v, sizeof(mat2)); }

static VALUE
mat2_write_into(int argc, VALUE *argv, VALUE self)
{
  VALUE buffer, offset;
  rb_scan_args(argc, argv, "11", &buffer, &offset);
  return cglm_write_into(buffer, mat2_ptr(self)->v, sizeof(mat2), offset);
}

static VALUE
mat2_get(int argc, VALUE *argv, VALUE self)
{
  rb_check_arity(argc, 2, 2);
  return mat_get_index((float *)mat2_ptr(self)->v, 2, argv[0], argv[1]);
}

static VALUE
mat2_set(int argc, VALUE *argv, VALUE self)
{
  rb_check_arity(argc, 3, 3);
  return mat_set_index((float *)mat2_ptr(self)->v, 2, argv[0], argv[1], argv[2]);
}

static VALUE
mat2_equal(VALUE self, VALUE other)
{
  if (!rb_obj_is_kind_of(other, cMat2)) return Qfalse;
  return cglm_floats_equal((float *)mat2_ptr(self)->v, (float *)mat2_ptr(other)->v, 4) ? Qtrue : Qfalse;
}

static VALUE
mat2_hash(VALUE self) { return cglm_hash_floats((float *)mat2_ptr(self)->v, 4); }

static VALUE
mat2_inspect(VALUE self)
{
  return mat_inspect_generic(self, (float *)mat2_ptr(self)->v, 2);
}

static VALUE
mat2_mul(VALUE self, VALUE other)
{
  if (rb_obj_is_kind_of(other, cMat2)) {
    VALUE obj = rb_obj_alloc(rb_obj_class(self));
    glm_mat2_mul(mat2_ptr(self)->v, mat2_ptr(other)->v, mat2_ptr(obj)->v);
    return obj;
  }
  if (rb_obj_is_kind_of(other, cVec2)) {
    VALUE obj = rb_obj_alloc(cVec2);
    glm_mat2_mulv(mat2_ptr(self)->v, get_vec2(other)->v, get_vec2(obj)->v);
    return obj;
  }
  rb_raise(rb_eTypeError, "CGLM::Mat2 can be multiplied by CGLM::Mat2 or CGLM::Vec2");
}

static VALUE
mat2_multiply_bang(VALUE self, VALUE other)
{
  cglm_mat2_t *p = mat2_ptr(self);
  glm_mat2_mul(p->v, mat2_ptr(other)->v, p->v);
  return self;
}

static VALUE
mat2_transpose(VALUE self)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_mat2_transpose_to(mat2_ptr(self)->v, mat2_ptr(obj)->v);
  return obj;
}

static VALUE
mat2_transpose_bang(VALUE self)
{
  glm_mat2_transpose(mat2_ptr(self)->v);
  return self;
}

static VALUE
mat2_inverse(VALUE self)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_mat2_inv(mat2_ptr(self)->v, mat2_ptr(obj)->v);
  return obj;
}

static VALUE
mat2_invert_bang(VALUE self)
{
  cglm_mat2_t tmp;
  glm_mat2_inv(mat2_ptr(self)->v, tmp.v);
  glm_mat2_copy(tmp.v, mat2_ptr(self)->v);
  return self;
}

static VALUE
mat2_determinant(VALUE self) { return cglm_float_value(glm_mat2_det(mat2_ptr(self)->v)); }

/* ------------------------------------------------------------------------- */
/* Mat3                                                                      */
/* ------------------------------------------------------------------------- */

static cglm_mat3_t *mat3_ptr(VALUE obj) { return get_mat3(obj); }

static VALUE
mat3_alloc(VALUE klass)
{
  cglm_mat3_t *ptr;
  VALUE obj = TypedData_Make_Struct(klass, cglm_mat3_t, &cglm_mat3_type, ptr);
  glm_mat3_identity(ptr->v);
  return obj;
}

static VALUE
mat3_initialize(int argc, VALUE *argv, VALUE self)
{
  cglm_mat3_t *p = mat3_ptr(self);
  if (argc == 0) return self;
  if (argc > 1) rb_error_arity(argc, 0, 1);
  if (rb_obj_is_kind_of(argv[0], cMat3)) {
    glm_mat3_copy(mat3_ptr(argv[0])->v, p->v);
    return self;
  }
  mat_parse_array(argv[0], 3, (float *)p->v, "CGLM::Mat3");
  return self;
}

static VALUE
mat3_s_create(int argc, VALUE *argv, VALUE klass)
{
  return mat_s_create_generic(argc, argv, klass, 3, "CGLM::Mat3");
}

static VALUE
mat3_s_identity(VALUE klass)
{
  VALUE obj = rb_obj_alloc(klass);
  glm_mat3_identity(get_mat3(obj)->v);
  return obj;
}

static VALUE
mat3_s_zero(VALUE klass)
{
  VALUE obj = rb_obj_alloc(klass);
  glm_mat3_zero(get_mat3(obj)->v);
  return obj;
}

static VALUE
mat3_s_multiply(int argc, VALUE *argv, VALUE klass)
{
  VALUE av, bv, outv;
  rb_scan_args(argc, argv, "21", &av, &bv, &outv);
  cglm_mat3_t *a = mat3_ptr(av);
  cglm_mat3_t *b = mat3_ptr(bv);
  VALUE out = NIL_P(outv) ? rb_obj_alloc(klass) : outv;
  cglm_mat3_t *o = mat3_ptr(out);
  glm_mat3_mul(a->v, b->v, o->v);
  return out;
}

static VALUE
mat3_s_from_quat(VALUE klass, VALUE quat)
{
  VALUE obj = rb_obj_alloc(klass);
  glm_quat_mat3(get_quat(quat)->v, get_mat3(obj)->v);
  return obj;
}

static VALUE
mat3_init_copy(VALUE self, VALUE orig)
{
  glm_mat3_copy(mat3_ptr(orig)->v, mat3_ptr(self)->v);
  return self;
}

static VALUE
mat3_to_a(VALUE self) { return mat_to_a_generic((float *)mat3_ptr(self)->v, 3); }

static VALUE
mat3_to_flat_a(VALUE self) { return mat_to_flat_a_generic((float *)mat3_ptr(self)->v, 3); }

static VALUE
mat3_to_bytes(VALUE self) { return cglm_bytes(mat3_ptr(self)->v, sizeof(mat3)); }

static VALUE
mat3_write_into(int argc, VALUE *argv, VALUE self)
{
  VALUE buffer, offset;
  rb_scan_args(argc, argv, "11", &buffer, &offset);
  return cglm_write_into(buffer, mat3_ptr(self)->v, sizeof(mat3), offset);
}

static VALUE
mat3_get(int argc, VALUE *argv, VALUE self)
{
  rb_check_arity(argc, 2, 2);
  return mat_get_index((float *)mat3_ptr(self)->v, 3, argv[0], argv[1]);
}

static VALUE
mat3_set(int argc, VALUE *argv, VALUE self)
{
  rb_check_arity(argc, 3, 3);
  return mat_set_index((float *)mat3_ptr(self)->v, 3, argv[0], argv[1], argv[2]);
}

static VALUE
mat3_equal(VALUE self, VALUE other)
{
  if (!rb_obj_is_kind_of(other, cMat3)) return Qfalse;
  return cglm_floats_equal((float *)mat3_ptr(self)->v, (float *)mat3_ptr(other)->v, 9) ? Qtrue : Qfalse;
}

static VALUE
mat3_hash(VALUE self) { return cglm_hash_floats((float *)mat3_ptr(self)->v, 9); }

static VALUE
mat3_inspect(VALUE self)
{
  return mat_inspect_generic(self, (float *)mat3_ptr(self)->v, 3);
}

static VALUE
mat3_mul(VALUE self, VALUE other)
{
  if (rb_obj_is_kind_of(other, cMat3)) {
    VALUE obj = rb_obj_alloc(rb_obj_class(self));
    glm_mat3_mul(mat3_ptr(self)->v, mat3_ptr(other)->v, mat3_ptr(obj)->v);
    return obj;
  }
  if (rb_obj_is_kind_of(other, cVec3)) {
    VALUE obj = rb_obj_alloc(cVec3);
    glm_mat3_mulv(mat3_ptr(self)->v, get_vec3(other)->v, get_vec3(obj)->v);
    return obj;
  }
  rb_raise(rb_eTypeError, "CGLM::Mat3 can be multiplied by CGLM::Mat3 or CGLM::Vec3");
}

static VALUE
mat3_multiply_bang(VALUE self, VALUE other)
{
  cglm_mat3_t *p = mat3_ptr(self);
  glm_mat3_mul(p->v, mat3_ptr(other)->v, p->v);
  return self;
}

static VALUE
mat3_transpose(VALUE self)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_mat3_transpose_to(mat3_ptr(self)->v, mat3_ptr(obj)->v);
  return obj;
}

static VALUE
mat3_transpose_bang(VALUE self)
{
  glm_mat3_transpose(mat3_ptr(self)->v);
  return self;
}

static VALUE
mat3_inverse(VALUE self)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_mat3_inv(mat3_ptr(self)->v, mat3_ptr(obj)->v);
  return obj;
}

static VALUE
mat3_invert_bang(VALUE self)
{
  cglm_mat3_t tmp;
  glm_mat3_inv(mat3_ptr(self)->v, tmp.v);
  glm_mat3_copy(tmp.v, mat3_ptr(self)->v);
  return self;
}

static VALUE
mat3_determinant(VALUE self) { return cglm_float_value(glm_mat3_det(mat3_ptr(self)->v)); }

static VALUE
mat3_to_quat(VALUE self)
{
  VALUE obj = rb_obj_alloc(cQuat);
  glm_mat3_quat(mat3_ptr(self)->v, get_quat(obj)->v);
  return obj;
}

/* ------------------------------------------------------------------------- */
/* Mat4                                                                      */
/* ------------------------------------------------------------------------- */

static cglm_mat4_t *mat4_ptr(VALUE obj) { return get_mat4(obj); }

static VALUE
mat4_alloc(VALUE klass)
{
  cglm_mat4_t *ptr;
  VALUE obj = TypedData_Make_Struct(klass, cglm_mat4_t, &cglm_mat4_type, ptr);
  glm_mat4_identity(ptr->v);
  return obj;
}

static VALUE
mat4_initialize(int argc, VALUE *argv, VALUE self)
{
  cglm_mat4_t *p = mat4_ptr(self);
  if (argc == 0) return self;
  if (argc > 1) rb_error_arity(argc, 0, 1);
  if (rb_obj_is_kind_of(argv[0], cMat4)) {
    glm_mat4_copy(mat4_ptr(argv[0])->v, p->v);
    return self;
  }
  mat_parse_array(argv[0], 4, (float *)p->v, "CGLM::Mat4");
  return self;
}

static VALUE
mat4_s_create(int argc, VALUE *argv, VALUE klass)
{
  return mat_s_create_generic(argc, argv, klass, 4, "CGLM::Mat4");
}

static VALUE
mat4_s_identity(VALUE klass)
{
  VALUE obj = rb_obj_alloc(klass);
  glm_mat4_identity(get_mat4(obj)->v);
  return obj;
}

static VALUE
mat4_s_zero(VALUE klass)
{
  VALUE obj = rb_obj_alloc(klass);
  glm_mat4_zero(get_mat4(obj)->v);
  return obj;
}

static VALUE
mat4_s_multiply(int argc, VALUE *argv, VALUE klass)
{
  VALUE av, bv, outv;
  rb_scan_args(argc, argv, "21", &av, &bv, &outv);
  cglm_mat4_t *a = mat4_ptr(av);
  cglm_mat4_t *b = mat4_ptr(bv);
  VALUE out = NIL_P(outv) ? rb_obj_alloc(klass) : outv;
  cglm_mat4_t *o = mat4_ptr(out);
  glm_mat4_mul(a->v, b->v, o->v);
  return out;
}

static VALUE
mat4_s_translation(int argc, VALUE *argv, VALUE klass)
{
  vec3 v;
  VALUE obj, x, y, z;
  if (argc == 1 && rb_obj_is_kind_of(argv[0], cVec3)) {
    glm_vec3_copy(get_vec3(argv[0])->v, v);
  } else {
    rb_scan_args(argc, argv, "3", &x, &y, &z);
    v[0] = cglm_num_to_float(x, "x");
    v[1] = cglm_num_to_float(y, "y");
    v[2] = cglm_num_to_float(z, "z");
  }
  obj = rb_obj_alloc(klass);
  glm_translate_make(get_mat4(obj)->v, v);
  return obj;
}

static VALUE
mat4_s_scaling(int argc, VALUE *argv, VALUE klass)
{
  vec3 v;
  VALUE obj;
  if (argc == 1 && rb_obj_is_kind_of(argv[0], cVec3)) {
    glm_vec3_copy(get_vec3(argv[0])->v, v);
  } else if (argc == 1) {
    float s = cglm_num_to_float(argv[0], "scale");
    v[0] = v[1] = v[2] = s;
  } else {
    read_vec3_coords(argc, argv, v, "scale");
  }
  obj = rb_obj_alloc(klass);
  glm_scale_make(get_mat4(obj)->v, v);
  return obj;
}

static VALUE
mat4_s_rotation(int argc, VALUE *argv, VALUE klass)
{
  rb_check_arity(argc, 2, 2);
  vec3 axis;
  cglm_vec3_t *a = get_vec3(argv[0]);
  glm_vec3_copy(a->v, axis);
  float angle = cglm_num_to_float(argv[1], "angle");
  VALUE obj = rb_obj_alloc(klass);
  glm_rotate_make(get_mat4(obj)->v, angle, axis);
  return obj;
}

static VALUE
mat4_s_rotation_x(VALUE klass, VALUE angle)
{
  VALUE obj = rb_obj_alloc(klass);
  glm_rotate_make(get_mat4(obj)->v, cglm_num_to_float(angle, "angle"), (vec3){1.0f, 0.0f, 0.0f});
  return obj;
}

static VALUE
mat4_s_rotation_y(VALUE klass, VALUE angle)
{
  VALUE obj = rb_obj_alloc(klass);
  glm_rotate_make(get_mat4(obj)->v, cglm_num_to_float(angle, "angle"), (vec3){0.0f, 1.0f, 0.0f});
  return obj;
}

static VALUE
mat4_s_rotation_z(VALUE klass, VALUE angle)
{
  VALUE obj = rb_obj_alloc(klass);
  glm_rotate_make(get_mat4(obj)->v, cglm_num_to_float(angle, "angle"), (vec3){0.0f, 0.0f, 1.0f});
  return obj;
}

static VALUE
mat4_s_from_quat(VALUE klass, VALUE quat)
{
  VALUE obj = rb_obj_alloc(klass);
  glm_quat_mat4(get_quat(quat)->v, get_mat4(obj)->v);
  return obj;
}

static VALUE
mat4_s_look_at(VALUE klass, VALUE eye, VALUE center, VALUE up)
{
  VALUE obj = rb_obj_alloc(klass);
  glm_lookat(get_vec3(eye)->v, get_vec3(center)->v, get_vec3(up)->v, get_mat4(obj)->v);
  return obj;
}

static VALUE
mat4_s_perspective(VALUE klass, VALUE fovy, VALUE aspect, VALUE nearv, VALUE farv)
{
  VALUE obj = rb_obj_alloc(klass);
  glm_perspective(cglm_num_to_float(fovy, "fovy"),
                  cglm_num_to_float(aspect, "aspect"),
                  cglm_num_to_float(nearv, "near"),
                  cglm_num_to_float(farv, "far"),
                  get_mat4(obj)->v);
  return obj;
}

static VALUE
mat4_s_ortho(VALUE klass, VALUE left, VALUE right, VALUE bottom, VALUE top, VALUE nearv, VALUE farv)
{
  VALUE obj = rb_obj_alloc(klass);
  glm_ortho(cglm_num_to_float(left, "left"),
            cglm_num_to_float(right, "right"),
            cglm_num_to_float(bottom, "bottom"),
            cglm_num_to_float(top, "top"),
            cglm_num_to_float(nearv, "near"),
            cglm_num_to_float(farv, "far"),
            get_mat4(obj)->v);
  return obj;
}

static VALUE
mat4_init_copy(VALUE self, VALUE orig)
{
  glm_mat4_copy(mat4_ptr(orig)->v, mat4_ptr(self)->v);
  return self;
}

static VALUE
mat4_to_a(VALUE self) { return mat_to_a_generic((float *)mat4_ptr(self)->v, 4); }

static VALUE
mat4_to_flat_a(VALUE self) { return mat_to_flat_a_generic((float *)mat4_ptr(self)->v, 4); }

static VALUE
mat4_to_bytes(VALUE self) { return cglm_bytes(mat4_ptr(self)->v, sizeof(mat4)); }

static VALUE
mat4_write_into(int argc, VALUE *argv, VALUE self)
{
  VALUE buffer, offset;
  rb_scan_args(argc, argv, "11", &buffer, &offset);
  return cglm_write_into(buffer, mat4_ptr(self)->v, sizeof(mat4), offset);
}

static VALUE
mat4_get(int argc, VALUE *argv, VALUE self)
{
  rb_check_arity(argc, 2, 2);
  return mat_get_index((float *)mat4_ptr(self)->v, 4, argv[0], argv[1]);
}

static VALUE
mat4_set(int argc, VALUE *argv, VALUE self)
{
  rb_check_arity(argc, 3, 3);
  return mat_set_index((float *)mat4_ptr(self)->v, 4, argv[0], argv[1], argv[2]);
}

static VALUE
mat4_equal(VALUE self, VALUE other)
{
  if (!rb_obj_is_kind_of(other, cMat4)) return Qfalse;
  return cglm_floats_equal((float *)mat4_ptr(self)->v, (float *)mat4_ptr(other)->v, 16) ? Qtrue : Qfalse;
}

static VALUE
mat4_hash(VALUE self) { return cglm_hash_floats((float *)mat4_ptr(self)->v, 16); }

static VALUE
mat4_inspect(VALUE self)
{
  return mat_inspect_generic(self, (float *)mat4_ptr(self)->v, 4);
}

static VALUE
mat4_mul(VALUE self, VALUE other)
{
  if (rb_obj_is_kind_of(other, cMat4)) {
    VALUE obj = rb_obj_alloc(rb_obj_class(self));
    glm_mat4_mul(mat4_ptr(self)->v, mat4_ptr(other)->v, mat4_ptr(obj)->v);
    return obj;
  }
  if (rb_obj_is_kind_of(other, cVec4)) {
    VALUE obj = rb_obj_alloc(cVec4);
    glm_mat4_mulv(mat4_ptr(self)->v, get_vec4(other)->v, get_vec4(obj)->v);
    return obj;
  }
  rb_raise(rb_eTypeError, "CGLM::Mat4 can be multiplied by CGLM::Mat4 or CGLM::Vec4");
}

static VALUE
mat4_multiply_bang(VALUE self, VALUE other)
{
  cglm_mat4_t *p = mat4_ptr(self);
  glm_mat4_mul(p->v, mat4_ptr(other)->v, p->v);
  return self;
}

static VALUE
mat4_transpose(VALUE self)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_mat4_transpose_to(mat4_ptr(self)->v, mat4_ptr(obj)->v);
  return obj;
}

static VALUE
mat4_transpose_bang(VALUE self)
{
  glm_mat4_transpose(mat4_ptr(self)->v);
  return self;
}

static VALUE
mat4_inverse(VALUE self)
{
  VALUE obj = rb_obj_alloc(rb_obj_class(self));
  glm_mat4_inv(mat4_ptr(self)->v, mat4_ptr(obj)->v);
  return obj;
}

static VALUE
mat4_invert_bang(VALUE self)
{
  cglm_mat4_t tmp;
  glm_mat4_inv(mat4_ptr(self)->v, tmp.v);
  glm_mat4_copy(tmp.v, mat4_ptr(self)->v);
  return self;
}

static VALUE
mat4_determinant(VALUE self) { return cglm_float_value(glm_mat4_det(mat4_ptr(self)->v)); }

static VALUE
mat4_transform_vec4(VALUE self, VALUE vec)
{
  VALUE obj = rb_obj_alloc(cVec4);
  glm_mat4_mulv(mat4_ptr(self)->v, get_vec4(vec)->v, get_vec4(obj)->v);
  return obj;
}

static VALUE
mat4_transform_point(VALUE self, VALUE vec)
{
  VALUE obj = rb_obj_alloc(cVec3);
  glm_mat4_mulv3(mat4_ptr(self)->v, get_vec3(vec)->v, 1.0f, get_vec3(obj)->v);
  return obj;
}

static VALUE
mat4_transform_direction(VALUE self, VALUE vec)
{
  VALUE obj = rb_obj_alloc(cVec3);
  glm_mat4_mulv3(mat4_ptr(self)->v, get_vec3(vec)->v, 0.0f, get_vec3(obj)->v);
  return obj;
}

static VALUE
mat4_transform_points(VALUE self, VALUE points)
{
  Check_Type(points, T_ARRAY);
  long len = RARRAY_LEN(points);
  VALUE result = rb_ary_new_capa(len);
  cglm_mat4_t *m = mat4_ptr(self);
  for (long i = 0; i < len; i++) {
    cglm_vec3_t *v = get_vec3(RARRAY_AREF(points, i));
    VALUE out = rb_obj_alloc(cVec3);
    glm_mat4_mulv3(m->v, v->v, 1.0f, get_vec3(out)->v);
    rb_ary_push(result, out);
  }
  return result;
}

static VALUE
mat4_transform_points_bang(VALUE self, VALUE points)
{
  Check_Type(points, T_ARRAY);
  long len = RARRAY_LEN(points);
  cglm_mat4_t *m = mat4_ptr(self);
  for (long i = 0; i < len; i++) {
    cglm_vec3_t *v = get_vec3(RARRAY_AREF(points, i));
    vec3 tmp;
    glm_mat4_mulv3(m->v, v->v, 1.0f, tmp);
    glm_vec3_copy(tmp, v->v);
  }
  return points;
}

static VALUE
mat4_to_quat(VALUE self)
{
  VALUE obj = rb_obj_alloc(cQuat);
  glm_mat4_quat(mat4_ptr(self)->v, get_quat(obj)->v);
  return obj;
}

/* ------------------------------------------------------------------------- */
/* Registration                                                              */
/* ------------------------------------------------------------------------- */

void
cglm_init_mat(void)
{
  cMat2 = rb_define_class_under(mCGLM, "Mat2", rb_cObject);
  cMat3 = rb_define_class_under(mCGLM, "Mat3", rb_cObject);
  cMat4 = rb_define_class_under(mCGLM, "Mat4", rb_cObject);

  rb_define_alloc_func(cMat2, mat2_alloc);
  rb_define_method(cMat2, "initialize", mat2_initialize, -1);
  rb_define_singleton_method(cMat2, "[]", mat2_s_create, -1);
  rb_define_singleton_method(cMat2, "identity", mat2_s_identity, 0);
  rb_define_singleton_method(cMat2, "zero", mat2_s_zero, 0);
  rb_define_singleton_method(cMat2, "multiply", mat2_s_multiply, -1);
  rb_define_method(cMat2, "initialize_copy", mat2_init_copy, 1);
  rb_define_method(cMat2, "to_a", mat2_to_a, 0);
  rb_define_method(cMat2, "to_flat_a", mat2_to_flat_a, 0);
  rb_define_method(cMat2, "to_bytes", mat2_to_bytes, 0);
  rb_define_method(cMat2, "write_into", mat2_write_into, -1);
  rb_define_method(cMat2, "[]", mat2_get, -1);
  rb_define_method(cMat2, "[]=", mat2_set, -1);
  rb_define_method(cMat2, "==", mat2_equal, 1);
  rb_define_method(cMat2, "eql?", mat2_equal, 1);
  rb_define_method(cMat2, "hash", mat2_hash, 0);
  rb_define_method(cMat2, "inspect", mat2_inspect, 0);
  rb_define_method(cMat2, "to_s", mat2_inspect, 0);
  rb_define_method(cMat2, "*", mat2_mul, 1);
  rb_define_method(cMat2, "multiply!", mat2_multiply_bang, 1);
  rb_define_method(cMat2, "transpose", mat2_transpose, 0);
  rb_define_method(cMat2, "transpose!", mat2_transpose_bang, 0);
  rb_define_method(cMat2, "inverse", mat2_inverse, 0);
  rb_define_method(cMat2, "invert!", mat2_invert_bang, 0);
  rb_define_method(cMat2, "determinant", mat2_determinant, 0);
  rb_define_method(cMat2, "det", mat2_determinant, 0);

  rb_define_alloc_func(cMat3, mat3_alloc);
  rb_define_method(cMat3, "initialize", mat3_initialize, -1);
  rb_define_singleton_method(cMat3, "[]", mat3_s_create, -1);
  rb_define_singleton_method(cMat3, "identity", mat3_s_identity, 0);
  rb_define_singleton_method(cMat3, "zero", mat3_s_zero, 0);
  rb_define_singleton_method(cMat3, "multiply", mat3_s_multiply, -1);
  rb_define_singleton_method(cMat3, "from_quat", mat3_s_from_quat, 1);
  rb_define_method(cMat3, "initialize_copy", mat3_init_copy, 1);
  rb_define_method(cMat3, "to_a", mat3_to_a, 0);
  rb_define_method(cMat3, "to_flat_a", mat3_to_flat_a, 0);
  rb_define_method(cMat3, "to_bytes", mat3_to_bytes, 0);
  rb_define_method(cMat3, "write_into", mat3_write_into, -1);
  rb_define_method(cMat3, "[]", mat3_get, -1);
  rb_define_method(cMat3, "[]=", mat3_set, -1);
  rb_define_method(cMat3, "==", mat3_equal, 1);
  rb_define_method(cMat3, "eql?", mat3_equal, 1);
  rb_define_method(cMat3, "hash", mat3_hash, 0);
  rb_define_method(cMat3, "inspect", mat3_inspect, 0);
  rb_define_method(cMat3, "to_s", mat3_inspect, 0);
  rb_define_method(cMat3, "*", mat3_mul, 1);
  rb_define_method(cMat3, "multiply!", mat3_multiply_bang, 1);
  rb_define_method(cMat3, "transpose", mat3_transpose, 0);
  rb_define_method(cMat3, "transpose!", mat3_transpose_bang, 0);
  rb_define_method(cMat3, "inverse", mat3_inverse, 0);
  rb_define_method(cMat3, "invert!", mat3_invert_bang, 0);
  rb_define_method(cMat3, "determinant", mat3_determinant, 0);
  rb_define_method(cMat3, "det", mat3_determinant, 0);
  rb_define_method(cMat3, "to_quat", mat3_to_quat, 0);

  rb_define_alloc_func(cMat4, mat4_alloc);
  rb_define_method(cMat4, "initialize", mat4_initialize, -1);
  rb_define_singleton_method(cMat4, "[]", mat4_s_create, -1);
  rb_define_singleton_method(cMat4, "identity", mat4_s_identity, 0);
  rb_define_singleton_method(cMat4, "zero", mat4_s_zero, 0);
  rb_define_singleton_method(cMat4, "multiply", mat4_s_multiply, -1);
  rb_define_singleton_method(cMat4, "translation", mat4_s_translation, -1);
  rb_define_singleton_method(cMat4, "scaling", mat4_s_scaling, -1);
  rb_define_singleton_method(cMat4, "rotation", mat4_s_rotation, -1);
  rb_define_singleton_method(cMat4, "rotation_x", mat4_s_rotation_x, 1);
  rb_define_singleton_method(cMat4, "rotation_y", mat4_s_rotation_y, 1);
  rb_define_singleton_method(cMat4, "rotation_z", mat4_s_rotation_z, 1);
  rb_define_singleton_method(cMat4, "from_quat", mat4_s_from_quat, 1);
  rb_define_singleton_method(cMat4, "look_at", mat4_s_look_at, 3);
  rb_define_singleton_method(cMat4, "perspective", mat4_s_perspective, 4);
  rb_define_singleton_method(cMat4, "ortho", mat4_s_ortho, 6);
  rb_define_singleton_method(cMat4, "orthographic", mat4_s_ortho, 6);
  rb_define_method(cMat4, "initialize_copy", mat4_init_copy, 1);
  rb_define_method(cMat4, "to_a", mat4_to_a, 0);
  rb_define_method(cMat4, "to_flat_a", mat4_to_flat_a, 0);
  rb_define_method(cMat4, "to_bytes", mat4_to_bytes, 0);
  rb_define_method(cMat4, "write_into", mat4_write_into, -1);
  rb_define_method(cMat4, "[]", mat4_get, -1);
  rb_define_method(cMat4, "[]=", mat4_set, -1);
  rb_define_method(cMat4, "==", mat4_equal, 1);
  rb_define_method(cMat4, "eql?", mat4_equal, 1);
  rb_define_method(cMat4, "hash", mat4_hash, 0);
  rb_define_method(cMat4, "inspect", mat4_inspect, 0);
  rb_define_method(cMat4, "to_s", mat4_inspect, 0);
  rb_define_method(cMat4, "*", mat4_mul, 1);
  rb_define_method(cMat4, "multiply!", mat4_multiply_bang, 1);
  rb_define_method(cMat4, "transpose", mat4_transpose, 0);
  rb_define_method(cMat4, "transpose!", mat4_transpose_bang, 0);
  rb_define_method(cMat4, "inverse", mat4_inverse, 0);
  rb_define_method(cMat4, "invert!", mat4_invert_bang, 0);
  rb_define_method(cMat4, "determinant", mat4_determinant, 0);
  rb_define_method(cMat4, "det", mat4_determinant, 0);
  rb_define_method(cMat4, "transform_vec4", mat4_transform_vec4, 1);
  rb_define_method(cMat4, "transform_point", mat4_transform_point, 1);
  rb_define_method(cMat4, "transform_direction", mat4_transform_direction, 1);
  rb_define_method(cMat4, "transform_points", mat4_transform_points, 1);
  rb_define_method(cMat4, "transform_points!", mat4_transform_points_bang, 1);
  rb_define_method(cMat4, "to_quat", mat4_to_quat, 0);
}
