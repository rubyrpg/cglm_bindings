# cglm_bindings

Native Ruby bindings for [CGLM](https://github.com/recp/cglm), the C OpenGL math library. It provides fixed-size `Vec2`/`Vec3`/`Vec4`, `Mat2`/`Mat3`/`Mat4` and `Quat` types backed directly by CGLM's C structs.

- **No per-object native allocation.** Each Ruby object carries its CGLM struct inline (TypedData), so no Fiddle wrappers or malloc per vector.
- **OpenGL-native conventions.** Column-major matrices, column-vector multiplication (`M * v`), float32 components. `to_bytes` / `write_into` copy the raw float32 buffer straight into an OpenGL uniform or instance buffer.
- **Value API and hot-path API.** `v + w`, `m * v`, `q.rotate(v)` return new values for gameplay code; `add!`, `scale!`, `multiply!`, `normalize!`, `Mat4.multiply(a, b, out)`, `transform_points` and `write_into` avoid allocations in hot paths.
- **CGLM is vendored** (`vendor/cglm`, v0.9.7) and compiled into the extension, so there is no runtime library dependency.

Only the core 3D math types above are bound at the moment (no AABB, ray, frustum, etc. wrappers yet).

## Building and testing

Requirements: Ruby >= 3.3.1 and a C compiler (RubyInstaller's MSYS2/UCRT toolchain on Windows).

```bash
bundle install
bundle exec rake compile   # build ext/cglm_native into lib/cglm_native.so
bundle exec rspec          # run the specs
bundle exec rake           # compile + specs
```

```ruby
require "cglm_bindings"
```

## Conventions

- **Precision:** all components are `float` (float32). Ruby values are converted to/from `Float` on the boundary.
- **Matrices:** stored and uploaded in column-major order, matching OpenGL/CGLM. Element access follows mathematical notation: `mat[row, col]`. `to_a` returns the flat column-major values in the same order as raw memory; `to_columns` returns nested columns; `to_bytes` and `write_into` produce the raw column-major float32 buffer for `glUniformMatrix4fv(..., transpose = GL_FALSE, ...)`. Constructors take nested columns or flat column-major values; no transposes or row-major conversions are needed.
- **Multiplication:** matrices multiply on the left of column vectors: `Matrix * Vec4`, `Mat4 * Mat4`. For a point use `mat.transform_point(vec3)` (w = 1) or `mat * CGLM::Vec4[x, y, z, 1]`; for a direction use `mat.transform_direction(vec3)` (w = 0).
- **Scalar multiplication:** scalars go on the right: `vec * 2.0` (or use `vec.scale!(2.0)`). `2.0 * vec` is intentionally unsupported and raises `TypeError`; Ruby's `coerce` protocol would require allocating a wrapper object and an argument pair on every call.
- **Quaternions:** stored as `[x, y, z, w]` (CGLM's order, scalar `w` last). `Quat#*` accepts a `Quat` (composition) or a `Vec3` (rotate). Angles are in radians unless stated otherwise; `Quat.from_euler(x, y, z, degrees: true)` (or `Quat.from_euler(vec3, degrees: true)`, or a trailing `true` positional argument) accepts degrees.
- **Aliasing:** `write_into` uses byte offsets; a `Mat4` writes 64 bytes, `Mat3` 36, `Mat2` 16, `Vec4`/`Quat` 16, `Vec3` 12, `Vec2` 8.
- **Errors:** wrong types raise `TypeError`; wrong arities/array shapes raise `ArgumentError`; out-of-range indices and too-small buffers raise `IndexError`. `write_into` raises `FrozenError` on frozen strings.

## Quick start

```ruby
require "cglm_bindings"

# Vectors
position = CGLM::Vec3[0.0, 1.0, 0.0]
forward  = CGLM::Vec3[0.0, 0.0, -1.0]

position += forward * 2.0          # => Vec3(0.0, 1.0, -2.0)
position.length                    # => 2.236...
position.normalize                 # => new normalized Vec3
position.normalize!                # => mutates position, returns self
forward.cross(CGLM::Vec3[0.0, 1.0, 0.0]) # => Vec3(1.0, 0.0, 0.0)
forward.dot(CGLM::Vec3[0.0, 0.0, 1.0])   # => -1.0

# Matrices
view = CGLM::Mat4.look_at(CGLM::Vec3[0, 0, 5], CGLM::Vec3.zero, CGLM::Vec3[0, 1, 0])
proj = CGLM::Mat4.perspective(Math::PI / 3, 16.0 / 9.0, 0.1, 100.0)
model = CGLM::Mat4.translation(1, 2, 3) * CGLM::Mat4.rotation_y(Math::PI / 4)
mvp = proj * view * model

world_point = model.transform_point(CGLM::Vec3[0, 0, 0]) # => Vec3(1, 2, 3)
clip = mvp * CGLM::Vec4[0.0, 0.0, 0.0, 1.0]
inverse = mvp.inverse
normalized = inverse * mvp                                   # ~= Mat4.identity

# Quaternions
turn = CGLM::Quat.from_axis_angle(CGLM::Vec3[0, 1, 0], Math::PI / 2)
rotated = turn.rotate(CGLM::Vec3[1, 0, 0])   # => Vec3(0, 0, -1)
turn = turn * CGLM::Quat.from_euler(0.1, 0.2, 0.3) # radians, XYZ order
turn_deg = CGLM::Quat.from_euler(0, 90, 0, degrees: true)
basis = turn.basis                           # => [Vec3 x-axis, Vec3 y-axis, Vec3 z-axis]
euler = turn.to_euler                        # => Vec3 radians
```

### OpenGL upload and zero-allocation paths

```ruby
# Raw column-major float32 bytes, ready for glUniformMatrix4fv with transpose = GL_FALSE.
# Pass these to whatever GL binding you use; cglm_bindings does not depend on one.
bytes = mvp.to_bytes                         # 64-byte binary String for Mat4

# Or write into a reusable buffer (e.g. an instancing VBO/string).
mat.write_into(buffer, index * 64)
vec.write_into(buffer, offset)               # 12 bytes for Vec3
quat.write_into(buffer, offset)              # 16 bytes

# Avoid intermediate allocations in loops.
out = CGLM::Mat4.zero
CGLM::Mat4.multiply(a, b, out)               # out = a * b
points = [CGLM::Vec3[0, 0, 0], CGLM::Vec3[1, 0, 0]]
model.transform_points(points)               # new array of transformed points
model.transform_points!(points)              # transform in place, returns points
```

`cglm_bindings` only produces values and raw bytes; it does not call OpenGL or depend on any particular GL binding. Pass `to_bytes` / `write_into` output to whichever OpenGL binding your application already uses.

## API overview

### `CGLM::Vec2`, `CGLM::Vec3`, `CGLM::Vec4`

| Area | Methods |
|---|---|
| Construction | `.new(x = 0, ...)`, `.[](x, ...)`, `.new(other_vec)`, `.new([x, ...])`, `.zero`, `.one` |
| Components | `x`, `y`, (`z`, `w`), `x=`, ..., `[]`, `[]=` (negative indices supported) |
| Arithmetic | `+`, `-`, `*` (scalar on the right), `/` (scalar), `-@`, `mul` (component-wise), `add!`, `sub!`, `mul!`, `scale!` |
| Geometry | `dot`, `cross` (`Vec2` returns scalar; `Vec3` returns `Vec3`), `length`/`magnitude`, `length_squared`/`magnitude_squared`, `normalize`, `normalize!`, `distance`, `distance_squared`, `lerp` |
| Buffers / value | `to_a`, `to_bytes`, `write_into(buffer, offset = 0)`, `==`, `eql?`, `hash`, `inspect`, `to_s`, `dup`/`clone` |

`normalize` follows CGLM: a near-zero vector normalizes to zero rather than raising.

### `CGLM::Mat2`, `CGLM::Mat3`, `CGLM::Mat4`

| Area | Methods |
|---|---|
| Construction | `.new` (identity), `.new(columns)` (nested column arrays), `.new(flat)` (column-major), `.[]` (column arguments or flat column-major), `.new(other_mat)`, `.identity`, `.zero` |
| Components | `[]`/`[]=` with `(row, col)` |
| Arithmetic | `*` (same-size matrix or vector), `multiply!(other)`, `.multiply(a, b, out = nil)`, `transpose`, `transpose!`, `inverse`, `invert!`, `determinant`/`det` |
| Buffers / value | `to_a` (flat column-major), `to_columns` (nested columns), `to_bytes` (column-major float32), `write_into(buffer, offset = 0)`, `==`, `eql?`, `hash`, `inspect`, `to_s`, `dup` |
| `Mat3` | `.from_quat(quat)`, `to_quat` |
| `Mat4` | `.from_quat`, `.translation(x, y, z)` / `.translation(Vec3)`, `.scaling(x, y, z)` / `.scaling(Vec3)` / `.scaling(uniform)`, `.rotation(axis_vec3, radians)`, `.rotation_x/y/z(radians)`, `.look_at(eye, center, up)`, `.perspective(fovy_radians, aspect, near, far)`, `.ortho`/`.orthographic(left, right, bottom, top, near, far)`, `transform_vec4(vec4)`, `transform_point(vec3)`, `transform_direction(vec3)`, `transform_points(points)`, `transform_points!(points)`, `to_quat` |

`transform_point` is an affine w = 1 transform (it does not perspective-divide). For projection matrices use `mat * Vec4` and divide by `w` yourself.

### `CGLM::Quat`

| Area | Methods |
|---|---|
| Construction | `.new(x = 0, y = 0, z = 0, w = 1)`, `.[]`, `.new(other_quat)`, `.new([x, y, z, w])`, `.identity`, `.from_xyzw(x, y, z, w)`, `.from_axis_angle(axis_vec3, radians)`, `.from_euler(x, y, z, degrees: false)` / `.from_euler(vec3, degrees: false)`, `.from_basis(x_axis, y_axis, z_axis)`, `.from_mat4(mat4)`, `.from_mat3(mat3)` |
| Components | `x`, `y`, `z`, `w`, setters, `[]`/`[]=` |
| Rotation | `*` (`Quat` composes, `Vec3` rotates), `rotate(vec3)`, `rotate_vector(vec3)`, `rotate!(vec3)` |
| Math | `conjugate`, `conjugate!`, `inverse`, `invert!`, `dot`, `length`/`magnitude`, `length_squared`, `normalize`, `normalize!`, `slerp(other, t)`, `lerp(other, t)`, `nlerp(other, t)` |
| Conversion | `to_mat4`, `to_mat3`, `to_euler` (Vec3 radians, XYZ), `basis` (three `Vec3` axes), `same_rotation?(other, tolerance = 1e-4)` |
| Buffers / value | `to_a`/`to_xyzw` ([x, y, z, w]), `to_bytes`, `write_into(buffer, offset = 0)`, `==`, `eql?`, `hash`, `inspect`, `to_s`, `dup` |

## Benchmarks

[`benchmark/cglm_vs_matrix.rb`](benchmark/cglm_vs_matrix.rb) compares `cglm_bindings` with the `matrix` gem across vectors, matrices and quaternion operations, reporting iterations per second, ratios and Ruby object allocations per call.

```bash
bundle exec ruby benchmark/cglm_vs_matrix.rb
bundle exec ruby benchmark/cglm_vs_matrix.rb --filter 'Vec3|Mat4' --time 0.3 --warmup 0.15
```

The script labels each row as a direct Matrix counterpart (`same`), a composed/hand-written Matrix equivalent (`equiv`), or CGLM-only (`only`). A snapshot from Windows x64 / Ruby 4.0.10 is in [`benchmark/RESULTS.md`](benchmark/RESULTS.md); rerun locally for your platform.

## License

MIT. CGLM is MIT; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and `vendor/cglm/LICENSE`.
