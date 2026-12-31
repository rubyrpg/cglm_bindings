#!/usr/bin/env ruby
# frozen_string_literal: true

# Microbenchmarks cglm_bindings against the matrix gem.
#
#   bundle exec ruby benchmark/cglm_vs_matrix.rb
#   bundle exec ruby benchmark/cglm_vs_matrix.rb --time 0.3 --warmup 0.15
#   bundle exec ruby benchmark/cglm_vs_matrix.rb --filter 'Vec3|Mat4'
#
# The "Mode" column is:
#   same  - Matrix has a direct counterpart (possibly with a different name).
#   equiv - Matrix needs a composed or hand-written expression for the same
#           workload; the Note column shows it.
#   only  - Matrix has no counterpart (it has no quaternion type, in-place API,
#           raw buffer API, or 3D transform/projection factories).
#
# Aliases that point at the same method in cglm_bindings are not benchmarked
# twice: magnitude, magnitude_squared, det, ortho, to_xyzw and rotate_vector.
# CGLM #to_s also aliases #inspect, but is measured separately to compare with
# Matrix#to_s. Overloads that only differ in convenience argument forms are
# folded into the primary row.

require "optparse"
require "benchmark/ips"
$LOAD_PATH.unshift(File.expand_path("../lib", __dir__))
require "cglm_bindings"
require "matrix"

options = {
  time: 0.3,
  warmup: 0.15,
  filter: nil,
  allocs: true
}

OptionParser.new do |parser|
  parser.banner = "Usage: bundle exec ruby benchmark/cglm_vs_matrix.rb [options]"
  parser.on("--time SECONDS", Float, "Measurement time per benchmark (default: 0.3)") do |value|
    options[:time] = value
  end
  parser.on("--warmup SECONDS", Float, "Warmup time per benchmark (default: 0.15)") do |value|
    options[:warmup] = value
  end
  parser.on("--filter REGEX", String, "Only run cases matching REGEX") do |value|
    options[:filter] = Regexp.new(value, Regexp::IGNORECASE)
  end
  parser.on("--[no-]allocs", "Measure Ruby object allocations per call (default: yes)") do |value|
    options[:allocs] = value
  end
end.parse!

BenchCase = Struct.new(:type_name, :group, :api, :mode, :cglm, :matrix, :note, keyword_init: true)
CASES = []

def add_case(type_name, group, api, cglm:, matrix: nil, mode: nil, note: nil)
  mode ||= matrix ? :same : :only
  CASES << BenchCase.new(type_name: type_name, group: group, api: api, mode: mode,
                         cglm: cglm, matrix: matrix, note: note)
end

VEC_A = {
  2 => [1.5, 2.0],
  3 => [1.5, 2.0, -3.0],
  4 => [1.5, 2.0, -3.0, 4.5]
}.freeze
VEC_B = {
  2 => [4.0, -1.0],
  3 => [4.0, -1.0, 2.5],
  4 => [4.0, -1.0, 2.5, 0.5]
}.freeze

MAT_A_COLS = {
  2 => [[4.0, 1.0], [1.0, 3.0]],
  3 => [[4.0, 1.0, 0.5], [1.0, 3.0, 0.25], [0.5, 0.25, 2.0]],
  4 => [
    [4.0, 1.0, 0.0, 0.0],
    [1.0, 3.0, 0.5, 0.0],
    [0.0, 0.5, 2.0, 0.0],
    [1.5, -2.0, 3.0, 1.0]
  ]
}.freeze
MAT_B_COLS = {
  2 => [[3.0, 0.5], [0.0, 2.0]],
  3 => [[3.0, 0.5, 0.0], [0.0, 2.0, 0.25], [0.5, 0.0, 4.0]],
  4 => [
    [3.0, 0.5, 0.0, 0.0],
    [0.0, 2.0, 0.25, 0.0],
    [0.5, 0.0, 4.0, 0.0],
    [1.0, 2.0, -1.0, 1.0]
  ]
}.freeze

def build_vector_cases(n)
  vec_class = CGLM.const_get("Vec#{n}")
  type_name = "CGLM::Vec#{n}"
  values = VEC_A.fetch(n)
  other_values = VEC_B.fetch(n)

  c_a = vec_class.new(*values)
  c_b = vec_class.new(*other_values)
  m_a = Vector.elements(values)
  m_b = Vector.elements(other_values)
  index = n - 1

  c_new = case n
          when 2 then -> { vec_class.new(1.5, 2.0) }
          when 3 then -> { vec_class.new(1.5, 2.0, -3.0) }
          when 4 then -> { vec_class.new(1.5, 2.0, -3.0, 4.5) }
          end
  c_create = case n
             when 2 then -> { vec_class[1.5, 2.0] }
             when 3 then -> { vec_class[1.5, 2.0, -3.0] }
             when 4 then -> { vec_class[1.5, 2.0, -3.0, 4.5] }
             end
  m_new = case n
          when 2 then -> { Vector[1.5, 2.0] }
          when 3 then -> { Vector[1.5, 2.0, -3.0] }
          when 4 then -> { Vector[1.5, 2.0, -3.0, 4.5] }
          end
  m_one = case n
          when 2 then -> { Vector[1.0, 1.0] }
          when 3 then -> { Vector[1.0, 1.0, 1.0] }
          when 4 then -> { Vector[1.0, 1.0, 1.0, 1.0] }
          end

  add_case(type_name, "Construction", ".new(x, ...)", cglm: c_new, matrix: m_new,
           note: "Matrix: Vector[x, ...]")
  add_case(type_name, "Construction", ".[]", cglm: c_create, matrix: m_new,
           note: "Matrix: Vector[x, ...]")
  add_case(type_name, "Construction", ".new(array)", cglm: -> { vec_class.new(values) },
           matrix: -> { Vector.elements(values) }, note: "Matrix: Vector.elements(array)")
  add_case(type_name, "Construction", ".new(other)", cglm: -> { vec_class.new(c_a) },
           matrix: -> { m_a.dup }, mode: :equiv, note: "Matrix: #dup")
  add_case(type_name, "Construction", ".zero", cglm: -> { vec_class.zero },
           matrix: -> { Vector.zero(n) })
  add_case(type_name, "Construction", ".one", cglm: -> { vec_class.one }, matrix: m_one,
           mode: :equiv, note: "Matrix: Vector[1.0, ...]")

  names = %w[x y z w].first(n)
  c_named_write = vec_class.new(*values)
  m_named_write = Vector.elements(values)
  readers = {
    "x" => -> { c_a.x },
    "y" => -> { c_a.y },
    "z" => -> { c_a.z },
    "w" => -> { c_a.w }
  }
  writers = {
    "x" => -> { c_named_write.x = 7.5 },
    "y" => -> { c_named_write.y = 7.5 },
    "z" => -> { c_named_write.z = 7.5 },
    "w" => -> { c_named_write.w = 7.5 }
  }
  names.each_with_index do |name, i|
    add_case(type_name, "Components", "##{name}", cglm: readers.fetch(name), matrix: -> { m_a[i] },
             mode: :equiv, note: "Matrix: v[#{i}]")
    add_case(type_name, "Components", "##{name}=", cglm: writers.fetch(name),
             matrix: -> { m_named_write[i] = 7.5 }, mode: :equiv, note: "Matrix: v[#{i}] = value")
  end
  c_index_write = vec_class.new(*values)
  m_index_write = Vector.elements(values)
  add_case(type_name, "Components", "#[]", cglm: -> { c_a[index] }, matrix: -> { m_a[index] })
  add_case(type_name, "Components", "#[]=", cglm: -> { c_index_write[index] = 7.5 },
           matrix: -> { m_index_write[index] = 7.5 })

  add_case(type_name, "Arithmetic", "#+", cglm: -> { c_a + c_b }, matrix: -> { m_a + m_b })
  add_case(type_name, "Arithmetic", "#-", cglm: -> { c_a - c_b }, matrix: -> { m_a - m_b })
  add_case(type_name, "Arithmetic", "#* scalar", cglm: -> { c_a * 2.5 }, matrix: -> { m_a * 2.5 })
  add_case(type_name, "Arithmetic", "#/ scalar", cglm: -> { c_a / 2.0 }, matrix: -> { m_a / 2.0 })
  add_case(type_name, "Arithmetic", "#-@", cglm: -> { -c_a }, matrix: -> { -m_a })

  add_case(type_name, "Geometry", "#dot", cglm: -> { c_a.dot(c_b) }, matrix: -> { m_a.dot(m_b) })
  if n == 2
    add_case(type_name, "Geometry", "#cross", cglm: -> { c_a.cross(c_b) },
             matrix: -> { m_a[0] * m_b[1] - m_a[1] * m_b[0] }, mode: :equiv,
             note: "Matrix: 2D scalar cross a[0]*b[1] - a[1]*b[0]")
  elsif n == 3
    add_case(type_name, "Geometry", "#cross", cglm: -> { c_a.cross(c_b) },
             matrix: -> { m_a.cross_product(m_b) }, note: "Matrix: #cross_product")
  end
  add_case(type_name, "Geometry", "#length", cglm: -> { c_a.length }, matrix: -> { m_a.magnitude },
           note: "Matrix: #magnitude")
  add_case(type_name, "Geometry", "#length_squared", cglm: -> { c_a.length_squared },
           matrix: -> { m_a.dot(m_a) }, mode: :equiv, note: "Matrix: v.dot(v)")
  add_case(type_name, "Geometry", "#normalize", cglm: -> { c_a.normalize }, matrix: -> { m_a.normalize })
  add_case(type_name, "Geometry", "#distance", cglm: -> { c_a.distance(c_b) },
           matrix: -> { (m_a - m_b).magnitude }, mode: :equiv, note: "Matrix: (a - b).magnitude")
  add_case(type_name, "Geometry", "#distance_squared", cglm: -> { c_a.distance_squared(c_b) },
           matrix: -> { d = m_a - m_b; d.dot(d) }, mode: :equiv, note: "Matrix: d = a - b; d.dot(d)")
  add_case(type_name, "Geometry", "#lerp", cglm: -> { c_a.lerp(c_b, 0.25) },
           matrix: -> { m_a + (m_b - m_a) * 0.25 }, mode: :equiv,
           note: "Matrix: a + (b - a) * t")

  c_eq = vec_class.new(*values)
  m_eq = Vector.elements(values)
  add_case(type_name, "Value / conversion", "#to_a", cglm: -> { c_a.to_a }, matrix: -> { m_a.to_a })
  add_case(type_name, "Value / conversion", "#==", cglm: -> { c_a == c_eq }, matrix: -> { m_a == m_eq })
  add_case(type_name, "Value / conversion", "#eql?", cglm: -> { c_a.eql?(c_eq) },
           matrix: -> { m_a.eql?(m_eq) })
  add_case(type_name, "Value / conversion", "#hash", cglm: -> { c_a.hash }, matrix: -> { m_a.hash })
  add_case(type_name, "Value / conversion", "#inspect", cglm: -> { c_a.inspect },
           matrix: -> { m_a.inspect })
  add_case(type_name, "Value / conversion", "#to_s", cglm: -> { c_a.to_s }, matrix: -> { m_a.to_s },
           note: "CGLM #to_s aliases #inspect")
  add_case(type_name, "Value / conversion", "#dup", cglm: -> { c_a.dup }, matrix: -> { m_a.dup })

  c_add_target = vec_class.new(*values)
  c_sub_target = vec_class.new(*values)
  c_mul_target = vec_class.new(*values)
  c_scale_target = vec_class.new(*values)
  c_normalize_target = vec_class.new(*values)
  c_unit = vec_class.one
  buffer = "\0" * 64

  add_case(type_name, "CGLM-only", "#mul", cglm: -> { c_a.mul(c_b) },
           note: "component-wise multiply; no Matrix::Vector API")
  add_case(type_name, "CGLM-only", "#mul!", cglm: -> { c_mul_target.mul!(c_unit) },
           note: "in-place; Matrix::Vector has no in-place API")
  add_case(type_name, "CGLM-only", "#add!", cglm: -> { c_add_target.add!(c_b) },
           note: "in-place; Matrix::Vector has no in-place API")
  add_case(type_name, "CGLM-only", "#sub!", cglm: -> { c_sub_target.sub!(c_b) },
           note: "in-place; Matrix::Vector has no in-place API")
  add_case(type_name, "CGLM-only", "#scale!", cglm: -> { c_scale_target.scale!(1.0) },
           note: "in-place; Matrix::Vector has no in-place API")
  add_case(type_name, "CGLM-only", "#normalize!", cglm: -> { c_normalize_target.normalize! },
           note: "in-place; Matrix::Vector has no in-place API")
  add_case(type_name, "CGLM-only", "#to_bytes", cglm: -> { c_a.to_bytes },
           note: "float32 bytes; no Matrix buffer API")
  add_case(type_name, "CGLM-only", "#write_into", cglm: -> { c_a.write_into(buffer, 16) },
           note: "writes float32 bytes at offset 16")
end

def build_matrix_cases(n)
  mat_class = CGLM.const_get("Mat#{n}")
  vec_class = CGLM.const_get("Vec#{n}")
  type_name = "CGLM::Mat#{n}"
  cols = MAT_A_COLS.fetch(n)
  b_cols = MAT_B_COLS.fetch(n)
  flat = cols.flatten.freeze
  vec_values = [1.5, -2.0, 0.5, 2.0].first(n)
  index_row = 1
  index_col = 0

  c_a = mat_class.new(cols)
  c_b = mat_class.new(b_cols)
  c_vec = vec_class.new(*vec_values)
  m_a = Matrix.columns(cols)
  m_b = Matrix.columns(b_cols)
  m_vec = Vector.elements(vec_values)

  c_create = case n
             when 2 then -> { mat_class[cols[0], cols[1]] }
             when 3 then -> { mat_class[cols[0], cols[1], cols[2]] }
             when 4 then -> { mat_class[cols[0], cols[1], cols[2], cols[3]] }
             end

  add_case(type_name, "Construction", ".identity", cglm: -> { mat_class.identity },
           matrix: -> { Matrix.identity(n) })
  add_case(type_name, "Construction", ".zero", cglm: -> { mat_class.zero },
           matrix: -> { Matrix.zero(n) })
  add_case(type_name, "Construction", ".new(columns)", cglm: -> { mat_class.new(cols) },
           matrix: -> { Matrix.columns(cols) }, note: "Matrix: Matrix.columns(cols)")
  add_case(type_name, "Construction", ".[] (columns)", cglm: c_create,
           matrix: -> { Matrix.columns(cols) }, note: "Matrix: Matrix.columns(cols)")
  add_case(type_name, "Construction", ".new(flat)", cglm: -> { mat_class.new(flat) },
           note: "column-major flat input; Matrix constructors are row-major")
  add_case(type_name, "Construction", ".new(other)", cglm: -> { mat_class.new(c_a) },
           matrix: -> { m_a.dup }, mode: :equiv, note: "Matrix: #dup")

  c_write = mat_class.new(cols)
  m_write = Matrix.columns(cols)
  add_case(type_name, "Components", "#[]", cglm: -> { c_a[index_row, index_col] },
           matrix: -> { m_a[index_row, index_col] })
  add_case(type_name, "Components", "#[]=", cglm: -> { c_write[index_row, index_col] = 7.5 },
           matrix: -> { m_write[index_row, index_col] = 7.5 })

  add_case(type_name, "Arithmetic", "#* (matrix)", cglm: -> { c_a * c_b }, matrix: -> { m_a * m_b })
  add_case(type_name, "Arithmetic", "#* (vector)", cglm: -> { c_a * c_vec }, matrix: -> { m_a * m_vec },
           note: n == 4 ? "Matrix: m * Vector4 (CGLM also has #transform_vec4)" : "Matrix: m * Vector")
  c_out = mat_class.zero
  c_multiply_target = mat_class.new(cols)
  c_identity = mat_class.identity
  add_case(type_name, "Arithmetic", ".multiply(a, b)", cglm: -> { mat_class.multiply(c_a, c_b) },
           note: "allocates result; no Matrix out-parameter API")
  add_case(type_name, "Arithmetic", ".multiply(a, b, out)", cglm: -> { mat_class.multiply(c_a, c_b, c_out) },
           note: "writes into supplied Mat; zero allocation")
  add_case(type_name, "Arithmetic", "#multiply!", cglm: -> { c_multiply_target.multiply!(c_identity) },
           note: "in-place; Matrix has no in-place API")

  add_case(type_name, "Linear algebra", "#transpose", cglm: -> { c_a.transpose },
           matrix: -> { m_a.transpose })
  c_transpose_target = mat_class.new(cols)
  add_case(type_name, "Linear algebra", "#transpose!", cglm: -> { c_transpose_target.transpose! },
           note: "in-place; Matrix has no in-place API")
  add_case(type_name, "Linear algebra", "#inverse", cglm: -> { c_a.inverse },
           matrix: -> { m_a.inverse })
  c_invert_target = mat_class.new(cols)
  add_case(type_name, "Linear algebra", "#invert!", cglm: -> { c_invert_target.invert! },
           note: "in-place; Matrix has no in-place API")
  add_case(type_name, "Linear algebra", "#determinant", cglm: -> { c_a.determinant },
           matrix: -> { m_a.determinant })

  c_eq = mat_class.new(cols)
  m_eq = Matrix.columns(cols)
  buffer = "\0" * 160
  add_case(type_name, "Value / conversion", "#to_a", cglm: -> { c_a.to_a }, matrix: -> { m_a.to_a },
           note: "CGLM column-major flat; Matrix row-major flat")
  add_case(type_name, "Value / conversion", "#to_columns", cglm: -> { c_a.to_columns },
           matrix: -> { m_a.column_vectors.map(&:to_a) }, mode: :equiv,
           note: "Matrix: column_vectors.map(&:to_a)")
  add_case(type_name, "Value / conversion", "#to_bytes", cglm: -> { c_a.to_bytes },
           note: "column-major float32 bytes; no Matrix buffer API")
  add_case(type_name, "Value / conversion", "#write_into", cglm: -> { c_a.write_into(buffer, 16) },
           note: "writes column-major float32 bytes at offset 16")
  add_case(type_name, "Value / conversion", "#==", cglm: -> { c_a == c_eq }, matrix: -> { m_a == m_eq })
  add_case(type_name, "Value / conversion", "#eql?", cglm: -> { c_a.eql?(c_eq) },
           matrix: -> { m_a.eql?(m_eq) })
  add_case(type_name, "Value / conversion", "#hash", cglm: -> { c_a.hash }, matrix: -> { m_a.hash })
  add_case(type_name, "Value / conversion", "#inspect", cglm: -> { c_a.inspect },
           matrix: -> { m_a.inspect })
  add_case(type_name, "Value / conversion", "#to_s", cglm: -> { c_a.to_s }, matrix: -> { m_a.to_s },
           note: "CGLM #to_s aliases #inspect")
  add_case(type_name, "Value / conversion", "#dup", cglm: -> { c_a.dup }, matrix: -> { m_a.dup })

  if n >= 3
    quat = CGLM::Quat.from_axis_angle(CGLM::Vec3[0.0, 1.0, 0.0], 0.7)
    c_rotation = mat_class.from_quat(quat)
    add_case(type_name, "Quaternion conversion", ".from_quat(quat)",
             cglm: -> { mat_class.from_quat(quat) }, note: "Matrix has no quaternion type")
    add_case(type_name, "Quaternion conversion", "#to_quat", cglm: -> { c_rotation.to_quat },
             note: "Matrix has no quaternion type")
  end

  return unless n == 4

  axis = CGLM::Vec3[0.0, 1.0, 0.0]
  c_rotation = CGLM::Mat4.rotation_y(0.7)
  angle = 0.7
  cos = Math.cos(angle)
  sin = Math.sin(angle)
  m_rotation = Matrix.rows([
    [cos, 0.0, sin, 0.0],
    [0.0, 1.0, 0.0, 0.0],
    [-sin, 0.0, cos, 0.0],
    [0.0, 0.0, 0.0, 1.0]
  ])

  add_case(type_name, "3D helpers", ".translation(x, y, z)",
           cglm: -> { CGLM::Mat4.translation(1.5, -2.0, 3.25) },
           matrix: -> { m = Matrix.identity(4); m[0, 3] = 1.5; m[1, 3] = -2.0; m[2, 3] = 3.25; m },
           mode: :equiv, note: "Matrix: Matrix.identity(4) + 3 []= writes")
  add_case(type_name, "3D helpers", ".scaling(x, y, z)",
           cglm: -> { CGLM::Mat4.scaling(2.0, 3.0, 4.0) },
           matrix: -> { Matrix.diagonal(2.0, 3.0, 4.0, 1.0) }, mode: :equiv,
           note: "Matrix: Matrix.diagonal(x, y, z, 1.0)")
  add_case(type_name, "3D helpers", ".scaling(scalar)",
           cglm: -> { CGLM::Mat4.scaling(2.0) },
           matrix: -> { Matrix.scalar(4, 2.0) }, mode: :equiv, note: "Matrix: Matrix.scalar(4, s)")
  add_case(type_name, "3D helpers", ".rotation_x(radians)",
           cglm: -> { CGLM::Mat4.rotation_x(0.7) },
           matrix: -> { c = Math.cos(0.7); s = Math.sin(0.7); Matrix.rows([[1.0, 0.0, 0.0, 0.0], [0.0, c, -s, 0.0], [0.0, s, c, 0.0], [0.0, 0.0, 0.0, 1.0]]) },
           mode: :equiv, note: "Matrix: hand-built Matrix.rows with cos/sin")
  add_case(type_name, "3D helpers", ".rotation_y(radians)",
           cglm: -> { CGLM::Mat4.rotation_y(0.7) },
           matrix: -> { c = Math.cos(0.7); s = Math.sin(0.7); Matrix.rows([[c, 0.0, s, 0.0], [0.0, 1.0, 0.0, 0.0], [-s, 0.0, c, 0.0], [0.0, 0.0, 0.0, 1.0]]) },
           mode: :equiv, note: "Matrix: hand-built Matrix.rows with cos/sin")
  add_case(type_name, "3D helpers", ".rotation_z(radians)",
           cglm: -> { CGLM::Mat4.rotation_z(0.7) },
           matrix: -> { c = Math.cos(0.7); s = Math.sin(0.7); Matrix.rows([[c, -s, 0.0, 0.0], [s, c, 0.0, 0.0], [0.0, 0.0, 1.0, 0.0], [0.0, 0.0, 0.0, 1.0]]) },
           mode: :equiv, note: "Matrix: hand-built Matrix.rows with cos/sin")
  add_case(type_name, "3D helpers", ".rotation(axis, radians)",
           cglm: -> { CGLM::Mat4.rotation(axis, 0.7) }, note: "axis-angle; no Matrix factory")
  eye = CGLM::Vec3[0.0, 0.0, 5.0]
  center = CGLM::Vec3[0.0, 0.0, 0.0]
  up = CGLM::Vec3[0.0, 1.0, 0.0]
  add_case(type_name, "3D helpers", ".look_at(eye, center, up)",
           cglm: -> { CGLM::Mat4.look_at(eye, center, up) }, note: "camera helper; no Matrix equivalent")
  add_case(type_name, "3D helpers", ".perspective(fovy, aspect, near, far)",
           cglm: -> { CGLM::Mat4.perspective(Math::PI / 3.0, 16.0 / 9.0, 0.1, 100.0) },
           note: "projection helper; no Matrix equivalent")
  add_case(type_name, "3D helpers", ".orthographic(l, r, b, t, n, f)",
           cglm: -> { CGLM::Mat4.orthographic(-4.0, 4.0, -3.0, 3.0, 0.5, 100.5) },
           note: "projection helper; no Matrix equivalent")

  point = CGLM::Vec3[1.5, -2.0, 0.5]
  direction = CGLM::Vec3[1.5, -2.0, 0.5]
  add_case(type_name, "3D helpers", "#transform_point",
           cglm: -> { c_a.transform_point(point) },
           matrix: -> { r = m_a * Vector[1.5, -2.0, 0.5, 1.0]; Vector[r[0], r[1], r[2]] },
           mode: :equiv, note: "Matrix: m * Vector[x, y, z, 1.0], drop w")
  add_case(type_name, "3D helpers", "#transform_direction",
           cglm: -> { c_a.transform_direction(direction) },
           matrix: -> { r = m_a * Vector[1.5, -2.0, 0.5, 0.0]; Vector[r[0], r[1], r[2]] },
           mode: :equiv, note: "Matrix: m * Vector[x, y, z, 0.0], drop w")

  c_points = Array.new(256) { |i| CGLM::Vec3[i * 0.01, i * 0.02, -i * 0.015] }
  m_points = Array.new(256) { |i| Vector[i * 0.01, i * 0.02, -i * 0.015] }
  c_points_bang = Array.new(256) { |i| CGLM::Vec3[i * 0.01, i * 0.02, -i * 0.015] }
  m_points_bang = Array.new(256) { |i| Vector[i * 0.01, i * 0.02, -i * 0.015] }
  add_case(type_name, "3D helpers", "#transform_points (256 points)",
           cglm: -> { c_a.transform_points(c_points) },
           matrix: -> { m_points.map { |p| r = m_a * Vector[p[0], p[1], p[2], 1.0]; Vector[r[0], r[1], r[2]] } },
           mode: :equiv, note: "Matrix: map with Vector4 multiply + new Vector3")
  add_case(type_name, "3D helpers", "#transform_points! (256 points)",
           cglm: -> { c_rotation.transform_points!(c_points_bang) },
           matrix: -> { m_points_bang.map! { |p| r = m_rotation * Vector[p[0], p[1], p[2], 1.0]; Vector[r[0], r[1], r[2]] } },
           mode: :equiv, note: "Matrix: map! replaces with new Vectors; rotation used to keep values bounded")
end

def build_quat_cases
  type_name = "CGLM::Quat"
  axis = CGLM::Vec3[0.0, 1.0, 0.0]
  x_axis = CGLM::Vec3[0.0, 1.0, 0.0]
  y_axis = CGLM::Vec3[-1.0, 0.0, 0.0]
  z_axis = CGLM::Vec3[0.0, 0.0, 1.0]
  q1 = CGLM::Quat.from_axis_angle(axis, 0.7)
  q2 = CGLM::Quat.from_euler(0.2, 0.3, 0.4)
  q_eq = CGLM::Quat.new(q1)
  vec = CGLM::Vec3[1.0, 2.0, -3.0]
  mat4 = CGLM::Mat4.from_quat(q1)
  mat3 = CGLM::Mat3.from_quat(q1)
  values = [0.1, 0.2, 0.3, 0.9].freeze
  buffer = "\0" * 64

  add_case(type_name, "Construction", ".new(x, y, z, w)", cglm: -> { CGLM::Quat.new(0.1, 0.2, 0.3, 0.9) })
  add_case(type_name, "Construction", ".[]", cglm: -> { CGLM::Quat[0.1, 0.2, 0.3, 0.9] })
  add_case(type_name, "Construction", ".new(array)", cglm: -> { CGLM::Quat.new(values) })
  add_case(type_name, "Construction", ".new(other)", cglm: -> { CGLM::Quat.new(q1) })
  add_case(type_name, "Construction", ".identity", cglm: -> { CGLM::Quat.identity })
  add_case(type_name, "Construction", ".from_xyzw(x, y, z, w)", cglm: -> { CGLM::Quat.from_xyzw(0.1, 0.2, 0.3, 0.9) })
  add_case(type_name, "Construction", ".from_axis_angle(axis, radians)", cglm: -> { CGLM::Quat.from_axis_angle(axis, 0.7) })
  add_case(type_name, "Construction", ".from_euler(x, y, z)", cglm: -> { CGLM::Quat.from_euler(0.2, 0.3, 0.4) })
  add_case(type_name, "Construction", ".from_basis(x, y, z)", cglm: -> { CGLM::Quat.from_basis(x_axis, y_axis, z_axis) })
  add_case(type_name, "Construction", ".from_mat4(mat4)", cglm: -> { CGLM::Quat.from_mat4(mat4) })
  add_case(type_name, "Construction", ".from_mat3(mat3)", cglm: -> { CGLM::Quat.from_mat3(mat3) })

  q_write = CGLM::Quat.new(q1)
  add_case(type_name, "Components", "#x", cglm: -> { q1.x })
  add_case(type_name, "Components", "#y", cglm: -> { q1.y })
  add_case(type_name, "Components", "#z", cglm: -> { q1.z })
  add_case(type_name, "Components", "#w", cglm: -> { q1.w })
  add_case(type_name, "Components", "#x=", cglm: -> { q_write.x = 0.5 })
  add_case(type_name, "Components", "#y=", cglm: -> { q_write.y = 0.5 })
  add_case(type_name, "Components", "#z=", cglm: -> { q_write.z = 0.5 })
  add_case(type_name, "Components", "#w=", cglm: -> { q_write.w = 0.5 })
  add_case(type_name, "Components", "#[]", cglm: -> { q1[1] })
  add_case(type_name, "Components", "#[]=", cglm: -> { q_write[1] = 0.5 })

  add_case(type_name, "Value / conversion", "#to_a", cglm: -> { q1.to_a })
  add_case(type_name, "Value / conversion", "#to_bytes", cglm: -> { q1.to_bytes })
  add_case(type_name, "Value / conversion", "#write_into", cglm: -> { q1.write_into(buffer, 16) })
  add_case(type_name, "Value / conversion", "#==", cglm: -> { q1 == q_eq })
  add_case(type_name, "Value / conversion", "#eql?", cglm: -> { q1.eql?(q_eq) })
  add_case(type_name, "Value / conversion", "#hash", cglm: -> { q1.hash })
  add_case(type_name, "Value / conversion", "#inspect", cglm: -> { q1.inspect })
  add_case(type_name, "Value / conversion", "#to_s", cglm: -> { q1.to_s })
  add_case(type_name, "Value / conversion", "#dup", cglm: -> { q1.dup })

  q_conjugate = CGLM::Quat.new(q1)
  q_invert = CGLM::Quat.new(q1)
  q_normalize = CGLM::Quat.new(q1)
  rotate_target = CGLM::Vec3[1.0, 2.0, -3.0]
  add_case(type_name, "Rotation / math", "#* (Quat)", cglm: -> { q1 * q2 })
  add_case(type_name, "Rotation / math", "#* (Vec3)", cglm: -> { q1 * vec })
  add_case(type_name, "Rotation / math", "#rotate", cglm: -> { q1.rotate(vec) })
  add_case(type_name, "Rotation / math", "#rotate!", cglm: -> { q1.rotate!(rotate_target) })
  add_case(type_name, "Rotation / math", "#conjugate", cglm: -> { q1.conjugate })
  add_case(type_name, "Rotation / math", "#conjugate!", cglm: -> { q_conjugate.conjugate! })
  add_case(type_name, "Rotation / math", "#inverse", cglm: -> { q1.inverse })
  add_case(type_name, "Rotation / math", "#invert!", cglm: -> { q_invert.invert! })
  add_case(type_name, "Rotation / math", "#dot", cglm: -> { q1.dot(q2) })
  add_case(type_name, "Rotation / math", "#length", cglm: -> { q1.length })
  add_case(type_name, "Rotation / math", "#length_squared", cglm: -> { q1.length_squared })
  add_case(type_name, "Rotation / math", "#normalize", cglm: -> { q1.normalize })
  add_case(type_name, "Rotation / math", "#normalize!", cglm: -> { q_normalize.normalize! })
  add_case(type_name, "Rotation / math", "#lerp", cglm: -> { q1.lerp(q2, 0.25) })
  add_case(type_name, "Rotation / math", "#nlerp", cglm: -> { q1.nlerp(q2, 0.25) })
  add_case(type_name, "Rotation / math", "#slerp", cglm: -> { q1.slerp(q2, 0.25) })
  add_case(type_name, "Rotation / math", "#same_rotation?", cglm: -> { q1.same_rotation?(q_eq) })
  add_case(type_name, "Rotation / math", "#to_mat4", cglm: -> { q1.to_mat4 })
  add_case(type_name, "Rotation / math", "#to_mat3", cglm: -> { q1.to_mat3 })
  add_case(type_name, "Rotation / math", "#to_euler", cglm: -> { q1.to_euler })
  add_case(type_name, "Rotation / math", "#basis", cglm: -> { q1.basis })
end

[2, 3, 4].each { |n| build_vector_cases(n) }
[2, 3, 4].each { |n| build_matrix_cases(n) }
build_quat_cases

selected = options[:filter] ? CASES.select do |bench_case|
  [bench_case.type_name, bench_case.group, bench_case.api, bench_case.note].compact.any? do |text|
    options[:filter].match?(text)
  end
end : CASES

abort "No benchmark cases matched #{options[:filter].inspect}" if selected.empty?

job = Benchmark::IPS::Job.new
job.config(time: options[:time], warmup: options[:warmup], quiet: true)

selected.each_with_index do |bench_case, i|
  job.report("#{i}:cglm", &bench_case.cglm)
  job.report("#{i}:matrix", &bench_case.matrix) if bench_case.matrix
end
job.run
entries = job.full_report.entries.to_h { |entry| [entry.label, entry] }

def allocations_per_call(action)
  GC.start
  before = GC.stat(:total_allocated_objects)
  200.times { action.call }
  after = GC.stat(:total_allocated_objects)
  (after - before).to_f / 200.0
end

allocs = {}
if options[:allocs]
  selected.each_with_index do |bench_case, i|
    allocs["#{i}:cglm"] = allocations_per_call(bench_case.cglm)
    allocs["#{i}:matrix"] = allocations_per_call(bench_case.matrix) if bench_case.matrix
  end
end

def format_ips(value)
  if value >= 1_000_000
    format("%.2fM", value / 1_000_000.0)
  elsif value >= 1_000
    format("%.1fk", value / 1_000.0)
  else
    format("%.1f", value)
  end
end

def format_ips_cell(entry)
  return "-" unless entry

  "#{format_ips(entry.ips)} +/-#{format('%.1f', entry.error_percentage)}%"
end

def format_allocs_cell(value)
  value ? format("%.1f", value) : "-"
end

selected_rows = selected.each_with_index.map do |bench_case, i|
  cglm_entry = entries.fetch("#{i}:cglm")
  matrix_entry = bench_case.matrix ? entries.fetch("#{i}:matrix") : nil
  ratio = matrix_entry ? cglm_entry.ips / matrix_entry.ips : nil
  {
    case: bench_case,
    cglm: cglm_entry,
    matrix: matrix_entry,
    cglm_allocs: allocs["#{i}:cglm"],
    matrix_allocs: bench_case.matrix ? allocs["#{i}:matrix"] : nil,
    ratio: ratio
  }
end

compared = selected_rows.select { |row| row[:ratio] }
ratios = compared.map { |row| row[:ratio] }
geomean = ratios.empty? ? nil : Math.exp(ratios.sum { |r| Math.log(r) } / ratios.length)
cglm_faster = compared.count { |row| row[:ratio] > 1.02 }
matrix_faster = compared.count { |row| row[:ratio] < 0.98 }
tied = compared.length - cglm_faster - matrix_faster
best = compared.sort_by { |row| -row[:ratio] }.first(8)
worst = compared.sort_by { |row| row[:ratio] }.first(8)

puts "# cglm_bindings vs matrix benchmark"
puts
puts "- Ruby: #{RUBY_DESCRIPTION}"
puts "- Platform: #{RUBY_PLATFORM}"
puts "- cglm_bindings: #{CGLM::VERSION}"
puts "- matrix: #{Matrix::VERSION}"
puts "- benchmark-ips: #{Benchmark::IPS::VERSION}"
puts "- Config: warmup=#{options[:warmup]}s, time=#{options[:time]}s per report, GC enabled"
puts "- Allocation counts: Ruby objects per call from GC.stat(:total_allocated_objects), 200 calls after warmup#{options[:allocs] ? '' : ' (disabled)'}"
if options[:filter]
  puts "- Filter: #{options[:filter].inspect}"
end
puts "- Ratio: cglm i/s / Matrix i/s; > 1.00 means cglm_bindings is faster."
puts "- Mode: `same` = direct Matrix counterpart (possibly a different method name); `equiv` = composed or hand-written Matrix workload (see Note); `only` = no Matrix counterpart."
puts "- Aliases (`magnitude`, `magnitude_squared`, `det`, `ortho`, `to_xyzw`, `rotate_vector`) are the same method pointer and are not benchmarked twice. CGLM `to_s` aliases `#inspect` but is listed separately for comparison with Matrix `to_s`."
puts
puts "## Summary"
puts
puts "- Cases reported: #{selected_rows.length} (#{compared.length} compared against Matrix, #{selected_rows.length - compared.length} CGLM-only)."
if compared.any?
  puts "- Compared cases: cglm_bindings faster in #{cglm_faster}, Matrix faster in #{matrix_faster}, within +/-2% in #{tied}."
  puts "- Geometric mean of cglm/Matrix ratios across compared cases: #{format('%.2f', geomean)}x."
  puts
  puts "### Largest cglm_bindings wins"
  puts
  puts "| API | Mode | cglm i/s | Matrix i/s | cglm/Matrix |"
  puts "|---|---|---:|---:|---:|"
  best.each do |row|
    bc = row[:case]
    puts "| #{bc.type_name} #{bc.api} | #{bc.mode} | #{format_ips(row[:cglm].ips)} | #{format_ips(row[:matrix].ips)} | #{format('%.2f', row[:ratio])}x |"
  end
  puts
  puts "### Smallest cglm_bindings wins / Matrix wins"
  puts
  puts "| API | Mode | cglm i/s | Matrix i/s | cglm/Matrix |"
  puts "|---|---|---:|---:|---:|"
  worst.each do |row|
    bc = row[:case]
    puts "| #{bc.type_name} #{bc.api} | #{bc.mode} | #{format_ips(row[:cglm].ips)} | #{format_ips(row[:matrix].ips)} | #{format('%.2f', row[:ratio])}x |"
  end
end
puts

selected_rows.group_by { |row| row[:case].type_name }.each do |type_name, rows|
  puts "## #{type_name}"
  puts
  puts "| Group | API | Mode | cglm i/s | Matrix i/s | cglm/Matrix | allocs cglm | allocs Matrix | Note |"
  puts "|---|---|---|---:|---:|---:|---:|---:|---|"
  rows.each do |row|
    bc = row[:case]
    ratio = row[:ratio] ? "#{format('%.2f', row[:ratio])}x" : "-"
    matrix_ips = format_ips_cell(row[:matrix])
    puts "| #{bc.group} | `#{bc.api}` | #{bc.mode} | #{format_ips_cell(row[:cglm])} | #{matrix_ips} | #{ratio} | #{format_allocs_cell(row[:cglm_allocs])} | #{format_allocs_cell(row[:matrix_allocs])} | #{bc.note} |"
  end
  puts
end
