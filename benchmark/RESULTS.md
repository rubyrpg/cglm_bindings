# cglm_bindings vs matrix benchmark

- Ruby: ruby 4.0.10 (2026-11-19 revision a704b7cd95) +PRISM [x64-mingw-ucrt]
- Platform: x64-mingw-ucrt
- cglm_bindings: 0.1.1
- matrix: 0.4.3
- benchmark-ips: 2.15.1
- Config: warmup=0.15s, time=0.3s per report, GC enabled
- Allocation counts: Ruby objects per call from GC.stat(:total_allocated_objects), 200 calls after warmup
- Ratio: cglm i/s / Matrix i/s; > 1.00 means cglm_bindings is faster.
- Mode: `same` = direct Matrix counterpart (possibly a different method name); `equiv` = composed or hand-written Matrix workload (see Note); `only` = no Matrix counterpart.
- Aliases (`magnitude`, `magnitude_squared`, `det`, `ortho`, `to_xyzw`, `rotate_vector`) are the same method pointer and are not benchmarked twice. CGLM `to_s` aliases `#inspect` but is listed separately for comparison with Matrix `to_s`.

## Summary

- Cases reported: 278 (171 compared against Matrix, 107 CGLM-only).
- Compared cases: cglm_bindings faster in 168, Matrix faster in 3, within +/-2% in 0.
- Geometric mean of cglm/Matrix ratios across compared cases: 5.58x.

### Largest cglm_bindings wins

| API | Mode | cglm i/s | Matrix i/s | cglm/Matrix |
|---|---|---:|---:|---:|
| CGLM::Mat4 #transform_points! (256 points) | equiv | 1.14M | 478.6 | 2379.46x |
| CGLM::Mat4 #inverse | same | 4.46M | 35.5k | 125.70x |
| CGLM::Mat4 #transform_points (256 points) | equiv | 35.0k | 594.0 | 58.95x |
| CGLM::Mat3 #inverse | same | 4.62M | 78.9k | 58.58x |
| CGLM::Mat4 #* (matrix) | same | 4.53M | 83.0k | 54.58x |
| CGLM::Vec4 #distance_squared | equiv | 13.45M | 343.1k | 39.20x |
| CGLM::Mat4 #transform_point | equiv | 5.76M | 151.0k | 38.13x |
| CGLM::Mat4 #transform_direction | equiv | 5.45M | 153.5k | 35.48x |

### Smallest cglm_bindings wins / Matrix wins

| API | Mode | cglm i/s | Matrix i/s | cglm/Matrix |
|---|---|---:|---:|---:|
| CGLM::Mat3 #inspect | same | 154.8k | 169.8k | 0.91x |
| CGLM::Mat2 #inspect | same | 480.4k | 516.2k | 0.93x |
| CGLM::Mat4 #inspect | same | 135.6k | 139.7k | 0.97x |
| CGLM::Mat4 #to_s | same | 134.2k | 118.0k | 1.14x |
| CGLM::Mat3 #to_s | same | 159.5k | 140.0k | 1.14x |
| CGLM::Vec2 #hash | same | 9.64M | 8.44M | 1.14x |
| CGLM::Vec4 #[] | same | 12.76M | 10.89M | 1.17x |
| CGLM::Vec3 #y | equiv | 16.13M | 13.50M | 1.19x |

## CGLM::Vec2

| Group | API | Mode | cglm i/s | Matrix i/s | cglm/Matrix | allocs cglm | allocs Matrix | Note |
|---|---|---|---:|---:|---:|---:|---:|---|
| Construction | `.new(x, ...)` | same | 4.93M +/-3.3% | 2.32M +/-11.2% | 2.12x | 1.0 | 2.0 | Matrix: Vector[x, ...] |
| Construction | `.[]` | same | 4.23M +/-7.9% | 2.08M +/-9.9% | 2.03x | 1.0 | 2.0 | Matrix: Vector[x, ...] |
| Construction | `.new(array)` | same | 5.28M +/-6.9% | 1.80M +/-16.3% | 2.93x | 1.0 | 2.0 | Matrix: Vector.elements(array) |
| Construction | `.new(other)` | equiv | 5.24M +/-3.9% | 2.18M +/-2.4% | 2.40x | 1.0 | 2.0 | Matrix: #dup |
| Construction | `.zero` | same | 4.92M +/-4.3% | 1.55M +/-10.3% | 3.17x | 1.0 | 2.0 |  |
| Construction | `.one` | equiv | 4.81M +/-2.1% | 2.32M +/-10.3% | 2.07x | 1.0 | 2.0 | Matrix: Vector[1.0, ...] |
| Components | `#x` | equiv | 14.59M +/-6.8% | 11.86M +/-5.1% | 1.23x | 0.0 | 0.0 | Matrix: v[0] |
| Components | `#x=` | equiv | 14.04M +/-6.3% | 2.07M +/-13.3% | 6.79x | 0.0 | 0.0 | Matrix: v[0] = value |
| Components | `#y` | equiv | 17.09M +/-9.8% | 11.30M +/-31.8% | 1.51x | 0.0 | 0.0 | Matrix: v[1] |
| Components | `#y=` | equiv | 13.13M +/-8.8% | 2.27M +/-11.1% | 5.78x | 0.0 | 0.0 | Matrix: v[1] = value |
| Components | `#[]` | same | 14.86M +/-6.9% | 9.49M +/-14.8% | 1.57x | 0.0 | 0.0 |  |
| Components | `#[]=` | same | 11.03M +/-13.5% | 2.92M +/-17.7% | 3.77x | 0.0 | 0.0 |  |
| Arithmetic | `#+` | same | 5.63M +/-2.0% | 786.5k +/-7.6% | 7.16x | 1.0 | 2.0 |  |
| Arithmetic | `#-` | same | 5.51M +/-6.5% | 759.1k +/-9.3% | 7.26x | 1.0 | 2.0 |  |
| Arithmetic | `#* scalar` | same | 5.73M +/-4.0% | 1.54M +/-11.7% | 3.71x | 1.0 | 2.0 |  |
| Arithmetic | `#/ scalar` | same | 5.39M +/-3.7% | 1.34M +/-9.5% | 4.02x | 1.0 | 2.0 |  |
| Arithmetic | `#-@` | same | 5.49M +/-1.8% | 1.51M +/-6.3% | 3.63x | 1.0 | 2.0 |  |
| Geometry | `#dot` | same | 14.75M +/-6.8% | 1.16M +/-7.5% | 12.68x | 0.0 | 0.0 |  |
| Geometry | `#cross` | equiv | 15.31M +/-8.0% | 5.34M +/-7.2% | 2.87x | 0.0 | 0.0 | Matrix: 2D scalar cross a[0]*b[1] - a[1]*b[0] |
| Geometry | `#length` | same | 14.81M +/-12.1% | 1.81M +/-4.1% | 8.18x | 0.0 | 2.0 | Matrix: #magnitude |
| Geometry | `#length_squared` | equiv | 16.11M +/-16.1% | 1.17M +/-15.6% | 13.83x | 0.0 | 0.0 | Matrix: v.dot(v) |
| Geometry | `#normalize` | same | 5.96M +/-3.0% | 771.0k +/-11.5% | 7.73x | 1.0 | 4.0 |  |
| Geometry | `#distance` | equiv | 13.17M +/-8.9% | 540.6k +/-16.4% | 24.37x | 0.0 | 4.0 | Matrix: (a - b).magnitude |
| Geometry | `#distance_squared` | equiv | 16.04M +/-16.9% | 530.6k +/-6.2% | 30.23x | 0.0 | 2.0 | Matrix: d = a - b; d.dot(d) |
| Geometry | `#lerp` | equiv | 5.40M +/-3.8% | 292.1k +/-10.5% | 18.48x | 1.0 | 6.0 | Matrix: a + (b - a) * t |
| Value / conversion | `#to_a` | same | 10.39M +/-13.8% | 4.87M +/-9.4% | 2.13x | 1.0 | 1.0 |  |
| Value / conversion | `#==` | same | 12.96M +/-9.8% | 2.97M +/-10.7% | 4.36x | 0.0 | 1.0 |  |
| Value / conversion | `#eql?` | same | 13.39M +/-8.4% | 3.06M +/-5.3% | 4.38x | 0.0 | 1.0 |  |
| Value / conversion | `#hash` | same | 9.64M +/-8.1% | 8.44M +/-12.8% | 1.14x | 1.0 | 0.0 |  |
| Value / conversion | `#inspect` | same | 1.68M +/-4.1% | 756.3k +/-1.1% | 2.22x | 1.0 | 5.0 |  |
| Value / conversion | `#to_s` | same | 1.64M +/-3.8% | 595.9k +/-2.9% | 2.75x | 1.0 | 8.0 | CGLM #to_s aliases #inspect |
| Value / conversion | `#dup` | same | 4.13M +/-4.2% | 2.12M +/-8.7% | 1.95x | 1.0 | 2.0 |  |
| CGLM-only | `#mul` | only | 5.82M +/-3.5% | - | - | 1.0 | - | component-wise multiply; no Matrix::Vector API |
| CGLM-only | `#mul!` | only | 12.31M +/-3.7% | - | - | 0.0 | - | in-place; Matrix::Vector has no in-place API |
| CGLM-only | `#add!` | only | 13.80M +/-4.0% | - | - | 0.0 | - | in-place; Matrix::Vector has no in-place API |
| CGLM-only | `#sub!` | only | 16.45M +/-10.3% | - | - | 0.0 | - | in-place; Matrix::Vector has no in-place API |
| CGLM-only | `#scale!` | only | 14.59M +/-8.2% | - | - | 0.0 | - | in-place; Matrix::Vector has no in-place API |
| CGLM-only | `#normalize!` | only | 16.30M +/-7.6% | - | - | 0.0 | - | in-place; Matrix::Vector has no in-place API |
| CGLM-only | `#to_bytes` | only | 10.41M +/-5.5% | - | - | 1.0 | - | float32 bytes; no Matrix buffer API |
| CGLM-only | `#write_into` | only | 15.06M +/-2.5% | - | - | 0.0 | - | writes float32 bytes at offset 16 |

## CGLM::Vec3

| Group | API | Mode | cglm i/s | Matrix i/s | cglm/Matrix | allocs cglm | allocs Matrix | Note |
|---|---|---|---:|---:|---:|---:|---:|---|
| Construction | `.new(x, ...)` | same | 5.05M +/-4.7% | 2.21M +/-11.6% | 2.29x | 1.0 | 2.0 | Matrix: Vector[x, ...] |
| Construction | `.[]` | same | 4.26M +/-7.2% | 2.21M +/-13.9% | 1.93x | 1.0 | 2.0 | Matrix: Vector[x, ...] |
| Construction | `.new(array)` | same | 5.04M +/-4.8% | 1.79M +/-4.7% | 2.82x | 1.0 | 2.0 | Matrix: Vector.elements(array) |
| Construction | `.new(other)` | equiv | 5.24M +/-2.5% | 2.14M +/-3.2% | 2.45x | 1.0 | 2.0 | Matrix: #dup |
| Construction | `.zero` | same | 4.79M +/-3.1% | 2.01M +/-10.3% | 2.39x | 1.0 | 2.0 |  |
| Construction | `.one` | equiv | 4.49M +/-4.2% | 2.17M +/-18.2% | 2.07x | 1.0 | 2.0 | Matrix: Vector[1.0, ...] |
| Components | `#x` | equiv | 16.30M +/-14.3% | 10.86M +/-8.7% | 1.50x | 0.0 | 0.0 | Matrix: v[0] |
| Components | `#x=` | equiv | 11.96M +/-5.8% | 2.21M +/-22.0% | 5.41x | 0.0 | 0.0 | Matrix: v[0] = value |
| Components | `#y` | equiv | 16.13M +/-8.6% | 13.50M +/-23.7% | 1.19x | 0.0 | 0.0 | Matrix: v[1] |
| Components | `#y=` | equiv | 14.30M +/-9.8% | 2.28M +/-9.2% | 6.27x | 0.0 | 0.0 | Matrix: v[1] = value |
| Components | `#z` | equiv | 18.10M +/-3.4% | 11.35M +/-17.5% | 1.60x | 0.0 | 0.0 | Matrix: v[2] |
| Components | `#z=` | equiv | 12.51M +/-10.1% | 2.63M +/-30.1% | 4.77x | 0.0 | 0.0 | Matrix: v[2] = value |
| Components | `#[]` | same | 14.35M +/-8.3% | 11.06M +/-18.1% | 1.30x | 0.0 | 0.0 |  |
| Components | `#[]=` | same | 11.34M +/-2.3% | 2.84M +/-14.4% | 3.99x | 0.0 | 0.0 |  |
| Arithmetic | `#+` | same | 5.38M +/-2.4% | 708.4k +/-7.0% | 7.59x | 1.0 | 2.0 |  |
| Arithmetic | `#-` | same | 5.05M +/-1.3% | 674.0k +/-5.8% | 7.49x | 1.0 | 2.0 |  |
| Arithmetic | `#* scalar` | same | 5.56M +/-5.2% | 1.37M +/-12.4% | 4.06x | 1.0 | 2.0 |  |
| Arithmetic | `#/ scalar` | same | 5.54M +/-3.6% | 1.32M +/-12.7% | 4.20x | 1.0 | 2.0 |  |
| Arithmetic | `#-@` | same | 5.44M +/-3.0% | 1.17M +/-7.6% | 4.64x | 1.0 | 2.0 |  |
| Geometry | `#dot` | same | 14.17M +/-6.1% | 1.08M +/-11.5% | 13.14x | 0.0 | 0.0 |  |
| Geometry | `#cross` | same | 5.51M +/-8.5% | 768.1k +/-18.9% | 7.17x | 1.0 | 3.0 | Matrix: #cross_product |
| Geometry | `#length` | same | 14.27M +/-7.4% | 1.56M +/-4.6% | 9.13x | 0.0 | 2.0 | Matrix: #magnitude |
| Geometry | `#length_squared` | equiv | 14.59M +/-8.6% | 949.3k +/-14.1% | 15.36x | 0.0 | 0.0 | Matrix: v.dot(v) |
| Geometry | `#normalize` | same | 5.60M +/-1.5% | 650.6k +/-0.8% | 8.60x | 1.0 | 4.0 |  |
| Geometry | `#distance` | equiv | 15.90M +/-9.5% | 476.8k +/-12.7% | 33.34x | 0.0 | 4.0 | Matrix: (a - b).magnitude |
| Geometry | `#distance_squared` | equiv | 16.01M +/-8.8% | 486.2k +/-10.9% | 32.92x | 0.0 | 2.0 | Matrix: d = a - b; d.dot(d) |
| Geometry | `#lerp` | equiv | 5.31M +/-1.7% | 268.2k +/-15.1% | 19.81x | 1.0 | 6.0 | Matrix: a + (b - a) * t |
| Value / conversion | `#to_a` | same | 10.27M +/-5.8% | 4.91M +/-5.3% | 2.09x | 1.0 | 1.0 |  |
| Value / conversion | `#==` | same | 12.90M +/-12.0% | 3.12M +/-3.3% | 4.14x | 0.0 | 1.0 |  |
| Value / conversion | `#eql?` | same | 14.46M +/-5.3% | 3.20M +/-6.3% | 4.53x | 0.0 | 1.0 |  |
| Value / conversion | `#hash` | same | 10.95M +/-2.8% | 8.73M +/-7.5% | 1.25x | 1.0 | 0.0 |  |
| Value / conversion | `#inspect` | same | 1.32M +/-3.4% | 638.0k +/-2.5% | 2.07x | 1.0 | 6.0 |  |
| Value / conversion | `#to_s` | same | 1.29M +/-2.5% | 499.0k +/-1.3% | 2.59x | 1.0 | 9.0 | CGLM #to_s aliases #inspect |
| Value / conversion | `#dup` | same | 4.21M +/-5.5% | 2.14M +/-3.8% | 1.97x | 1.0 | 2.0 |  |
| CGLM-only | `#mul` | only | 5.51M +/-2.4% | - | - | 1.0 | - | component-wise multiply; no Matrix::Vector API |
| CGLM-only | `#mul!` | only | 15.07M +/-9.5% | - | - | 0.0 | - | in-place; Matrix::Vector has no in-place API |
| CGLM-only | `#add!` | only | 10.48M +/-6.2% | - | - | 0.0 | - | in-place; Matrix::Vector has no in-place API |
| CGLM-only | `#sub!` | only | 12.60M +/-4.6% | - | - | 0.0 | - | in-place; Matrix::Vector has no in-place API |
| CGLM-only | `#scale!` | only | 15.01M +/-10.9% | - | - | 0.0 | - | in-place; Matrix::Vector has no in-place API |
| CGLM-only | `#normalize!` | only | 15.49M +/-3.1% | - | - | 0.0 | - | in-place; Matrix::Vector has no in-place API |
| CGLM-only | `#to_bytes` | only | 9.53M +/-7.2% | - | - | 1.0 | - | float32 bytes; no Matrix buffer API |
| CGLM-only | `#write_into` | only | 12.73M +/-2.8% | - | - | 0.0 | - | writes float32 bytes at offset 16 |

## CGLM::Vec4

| Group | API | Mode | cglm i/s | Matrix i/s | cglm/Matrix | allocs cglm | allocs Matrix | Note |
|---|---|---|---:|---:|---:|---:|---:|---|
| Construction | `.new(x, ...)` | same | 4.84M +/-4.3% | 2.14M +/-3.3% | 2.26x | 1.0 | 2.0 | Matrix: Vector[x, ...] |
| Construction | `.[]` | same | 4.17M +/-5.8% | 2.04M +/-4.1% | 2.05x | 1.0 | 2.0 | Matrix: Vector[x, ...] |
| Construction | `.new(array)` | same | 4.73M +/-2.6% | 1.61M +/-6.0% | 2.93x | 1.0 | 2.0 | Matrix: Vector.elements(array) |
| Construction | `.new(other)` | equiv | 5.10M +/-4.6% | 2.20M +/-6.6% | 2.32x | 1.0 | 2.0 | Matrix: #dup |
| Construction | `.zero` | same | 4.66M +/-3.1% | 1.61M +/-8.3% | 2.89x | 1.0 | 2.0 |  |
| Construction | `.one` | equiv | 4.76M +/-4.1% | 2.18M +/-5.9% | 2.18x | 1.0 | 2.0 | Matrix: Vector[1.0, ...] |
| Components | `#x` | equiv | 15.58M +/-26.8% | 10.85M +/-8.0% | 1.44x | 0.0 | 0.0 | Matrix: v[0] |
| Components | `#x=` | equiv | 12.82M +/-8.3% | 2.02M +/-1.4% | 6.34x | 0.0 | 0.0 | Matrix: v[0] = value |
| Components | `#y` | equiv | 15.53M +/-1.9% | 11.37M +/-10.2% | 1.37x | 0.0 | 0.0 | Matrix: v[1] |
| Components | `#y=` | equiv | 15.07M +/-4.4% | 2.09M +/-13.9% | 7.21x | 0.0 | 0.0 | Matrix: v[1] = value |
| Components | `#z` | equiv | 13.85M +/-3.7% | 9.38M +/-4.3% | 1.48x | 0.0 | 0.0 | Matrix: v[2] |
| Components | `#z=` | equiv | 13.04M +/-5.9% | 2.76M +/-14.8% | 4.72x | 0.0 | 0.0 | Matrix: v[2] = value |
| Components | `#w` | equiv | 16.43M +/-4.5% | 10.05M +/-5.5% | 1.63x | 0.0 | 0.0 | Matrix: v[3] |
| Components | `#w=` | equiv | 13.44M +/-7.9% | 2.05M +/-12.2% | 6.54x | 0.0 | 0.0 | Matrix: v[3] = value |
| Components | `#[]` | same | 12.76M +/-5.3% | 10.89M +/-27.3% | 1.17x | 0.0 | 0.0 |  |
| Components | `#[]=` | same | 13.22M +/-4.8% | 2.69M +/-7.2% | 4.91x | 0.0 | 0.0 |  |
| Arithmetic | `#+` | same | 5.53M +/-3.4% | 550.8k +/-1.9% | 10.04x | 1.0 | 2.0 |  |
| Arithmetic | `#-` | same | 5.40M +/-4.9% | 673.2k +/-14.6% | 8.02x | 1.0 | 2.0 |  |
| Arithmetic | `#* scalar` | same | 5.53M +/-2.9% | 1.11M +/-3.4% | 4.97x | 1.0 | 2.0 |  |
| Arithmetic | `#/ scalar` | same | 5.38M +/-2.5% | 1.24M +/-4.0% | 4.34x | 1.0 | 2.0 |  |
| Arithmetic | `#-@` | same | 6.00M +/-3.8% | 1.08M +/-6.1% | 5.56x | 1.0 | 2.0 |  |
| Geometry | `#dot` | same | 12.82M +/-5.0% | 814.5k +/-1.9% | 15.74x | 0.0 | 0.0 |  |
| Geometry | `#length` | same | 14.45M +/-8.8% | 1.39M +/-3.8% | 10.42x | 0.0 | 2.0 | Matrix: #magnitude |
| Geometry | `#length_squared` | equiv | 15.20M +/-12.8% | 711.7k +/-5.0% | 21.36x | 0.0 | 0.0 | Matrix: v.dot(v) |
| Geometry | `#normalize` | same | 5.79M +/-1.5% | 559.0k +/-2.7% | 10.36x | 1.0 | 4.0 |  |
| Geometry | `#distance` | equiv | 13.01M +/-8.4% | 433.0k +/-7.7% | 30.06x | 0.0 | 4.0 | Matrix: (a - b).magnitude |
| Geometry | `#distance_squared` | equiv | 13.45M +/-12.2% | 343.1k +/-16.4% | 39.20x | 0.0 | 2.0 | Matrix: d = a - b; d.dot(d) |
| Geometry | `#lerp` | equiv | 5.42M +/-3.5% | 241.4k +/-15.1% | 22.47x | 1.0 | 6.0 | Matrix: a + (b - a) * t |
| Value / conversion | `#to_a` | same | 6.66M +/-1.1% | 4.75M +/-2.5% | 1.40x | 1.0 | 1.0 |  |
| Value / conversion | `#==` | same | 12.70M +/-5.2% | 4.92M +/-8.1% | 2.58x | 0.0 | 0.0 |  |
| Value / conversion | `#eql?` | same | 12.40M +/-8.8% | 5.28M +/-16.6% | 2.35x | 0.0 | 0.0 |  |
| Value / conversion | `#hash` | same | 9.40M +/-7.1% | 7.77M +/-9.2% | 1.21x | 1.0 | 0.0 |  |
| Value / conversion | `#inspect` | same | 1.05M +/-2.6% | 442.4k +/-2.0% | 2.38x | 1.0 | 7.0 |  |
| Value / conversion | `#to_s` | same | 1.01M +/-1.8% | 366.0k +/-0.4% | 2.77x | 1.0 | 10.0 | CGLM #to_s aliases #inspect |
| Value / conversion | `#dup` | same | 4.06M +/-3.7% | 2.10M +/-6.0% | 1.93x | 1.0 | 2.0 |  |
| CGLM-only | `#mul` | only | 5.24M +/-4.3% | - | - | 1.0 | - | component-wise multiply; no Matrix::Vector API |
| CGLM-only | `#mul!` | only | 12.06M +/-1.1% | - | - | 0.0 | - | in-place; Matrix::Vector has no in-place API |
| CGLM-only | `#add!` | only | 16.21M +/-9.6% | - | - | 0.0 | - | in-place; Matrix::Vector has no in-place API |
| CGLM-only | `#sub!` | only | 13.13M +/-6.3% | - | - | 0.0 | - | in-place; Matrix::Vector has no in-place API |
| CGLM-only | `#scale!` | only | 16.58M +/-7.8% | - | - | 0.0 | - | in-place; Matrix::Vector has no in-place API |
| CGLM-only | `#normalize!` | only | 16.89M +/-5.4% | - | - | 0.0 | - | in-place; Matrix::Vector has no in-place API |
| CGLM-only | `#to_bytes` | only | 7.08M +/-4.9% | - | - | 1.0 | - | float32 bytes; no Matrix buffer API |
| CGLM-only | `#write_into` | only | 13.41M +/-13.7% | - | - | 0.0 | - | writes float32 bytes at offset 16 |

## CGLM::Mat2

| Group | API | Mode | cglm i/s | Matrix i/s | cglm/Matrix | allocs cglm | allocs Matrix | Note |
|---|---|---|---:|---:|---:|---:|---:|---|
| Construction | `.identity` | same | 5.63M +/-3.9% | 878.0k +/-5.1% | 6.42x | 1.0 | 6.0 |  |
| Construction | `.zero` | same | 5.49M +/-1.3% | 1.30M +/-4.7% | 4.21x | 1.0 | 4.0 |  |
| Construction | `.new(columns)` | same | 4.83M +/-5.4% | 649.6k +/-5.0% | 7.44x | 1.0 | 5.0 | Matrix: Matrix.columns(cols) |
| Construction | `.[] (columns)` | same | 3.16M +/-5.0% | 590.1k +/-5.5% | 5.35x | 2.0 | 5.0 | Matrix: Matrix.columns(cols) |
| Construction | `.new(flat)` | only | 4.83M +/-1.8% | - | - | 1.0 | - | column-major flat input; Matrix constructors are row-major |
| Construction | `.new(other)` | equiv | 5.13M +/-5.5% | 1.34M +/-7.8% | 3.82x | 1.0 | 4.0 | Matrix: #dup |
| Components | `#[]` | same | 13.37M +/-21.8% | 9.81M +/-16.2% | 1.36x | 0.0 | 0.0 |  |
| Components | `#[]=` | same | 13.44M +/-27.0% | 1.31M +/-24.4% | 10.27x | 0.0 | 0.0 |  |
| Arithmetic | `#* (matrix)` | same | 5.21M +/-7.7% | 397.2k +/-9.7% | 13.12x | 1.0 | 4.0 |  |
| Arithmetic | `#* (vector)` | same | 5.27M +/-2.0% | 273.7k +/-9.3% | 19.27x | 1.0 | 12.0 | Matrix: m * Vector |
| Arithmetic | `.multiply(a, b)` | only | 4.82M +/-4.4% | - | - | 1.0 | - | allocates result; no Matrix out-parameter API |
| Arithmetic | `.multiply(a, b, out)` | only | 12.91M +/-10.2% | - | - | 0.0 | - | writes into supplied Mat; zero allocation |
| Arithmetic | `#multiply!` | only | 15.09M +/-8.8% | - | - | 0.0 | - | in-place; Matrix has no in-place API |
| Linear algebra | `#transpose` | same | 5.53M +/-3.3% | 1.44M +/-7.3% | 3.84x | 1.0 | 4.0 |  |
| Linear algebra | `#transpose!` | only | 15.26M +/-11.9% | - | - | 0.0 | - | in-place; Matrix has no in-place API |
| Linear algebra | `#inverse` | same | 5.36M +/-3.7% | 170.0k +/-14.7% | 31.51x | 1.0 | 14.0 |  |
| Linear algebra | `#invert!` | only | 16.27M +/-16.4% | - | - | 0.0 | - | in-place; Matrix has no in-place API |
| Linear algebra | `#determinant` | same | 14.66M +/-8.9% | 2.81M +/-15.5% | 5.22x | 0.0 | 0.0 |  |
| Value / conversion | `#to_a` | same | 6.45M +/-5.8% | 2.11M +/-0.8% | 3.06x | 1.0 | 3.0 | CGLM column-major flat; Matrix row-major flat |
| Value / conversion | `#to_columns` | equiv | 5.64M +/-2.1% | 382.7k +/-8.2% | 14.73x | 3.0 | 8.0 | Matrix: column_vectors.map(&:to_a) |
| Value / conversion | `#to_bytes` | only | 6.84M +/-0.3% | - | - | 1.0 | - | column-major float32 bytes; no Matrix buffer API |
| Value / conversion | `#write_into` | only | 11.86M +/-10.3% | - | - | 0.0 | - | writes column-major float32 bytes at offset 16 |
| Value / conversion | `#==` | same | 12.18M +/-3.1% | 1.34M +/-1.3% | 9.07x | 0.0 | 3.0 |  |
| Value / conversion | `#eql?` | same | 13.49M +/-11.2% | 1.42M +/-5.1% | 9.52x | 0.0 | 3.0 |  |
| Value / conversion | `#hash` | same | 9.60M +/-3.1% | 2.15M +/-1.9% | 4.47x | 1.0 | 0.0 |  |
| Value / conversion | `#inspect` | same | 480.4k +/-1.1% | 516.2k +/-2.8% | 0.93x | 11.0 | 8.0 |  |
| Value / conversion | `#to_s` | same | 489.5k +/-2.5% | 348.0k +/-5.8% | 1.41x | 11.0 | 25.0 | CGLM #to_s aliases #inspect |
| Value / conversion | `#dup` | same | 4.18M +/-4.1% | 1.40M +/-5.6% | 2.99x | 1.0 | 4.0 |  |

## CGLM::Mat3

| Group | API | Mode | cglm i/s | Matrix i/s | cglm/Matrix | allocs cglm | allocs Matrix | Note |
|---|---|---|---:|---:|---:|---:|---:|---|
| Construction | `.identity` | same | 5.46M +/-3.5% | 716.9k +/-5.4% | 7.62x | 1.0 | 7.0 |  |
| Construction | `.zero` | same | 5.35M +/-1.6% | 1.03M +/-8.6% | 5.20x | 1.0 | 5.0 |  |
| Construction | `.new(columns)` | same | 4.53M +/-6.5% | 536.1k +/-5.0% | 8.46x | 1.0 | 6.0 | Matrix: Matrix.columns(cols) |
| Construction | `.[] (columns)` | same | 2.94M +/-0.9% | 554.3k +/-8.9% | 5.30x | 2.0 | 6.0 | Matrix: Matrix.columns(cols) |
| Construction | `.new(flat)` | only | 4.67M +/-2.0% | - | - | 1.0 | - | column-major flat input; Matrix constructors are row-major |
| Construction | `.new(other)` | equiv | 5.05M +/-3.6% | 1.17M +/-8.2% | 4.33x | 1.0 | 5.0 | Matrix: #dup |
| Components | `#[]` | same | 11.89M +/-10.9% | 8.43M +/-14.0% | 1.41x | 0.0 | 0.0 |  |
| Components | `#[]=` | same | 12.65M +/-9.2% | 1.02M +/-30.0% | 12.38x | 0.0 | 0.0 |  |
| Arithmetic | `#* (matrix)` | same | 4.85M +/-4.0% | 183.5k +/-1.8% | 26.43x | 1.0 | 5.0 |  |
| Arithmetic | `#* (vector)` | same | 5.22M +/-3.3% | 209.1k +/-10.2% | 24.98x | 1.0 | 14.0 | Matrix: m * Vector |
| Arithmetic | `.multiply(a, b)` | only | 4.88M +/-3.8% | - | - | 1.0 | - | allocates result; no Matrix out-parameter API |
| Arithmetic | `.multiply(a, b, out)` | only | 11.87M +/-29.1% | - | - | 0.0 | - | writes into supplied Mat; zero allocation |
| Arithmetic | `#multiply!` | only | 13.44M +/-6.3% | - | - | 0.0 | - | in-place; Matrix has no in-place API |
| Linear algebra | `#transpose` | same | 5.50M +/-4.5% | 1.48M +/-2.5% | 3.72x | 1.0 | 5.0 |  |
| Linear algebra | `#transpose!` | only | 14.60M +/-3.3% | - | - | 0.0 | - | in-place; Matrix has no in-place API |
| Linear algebra | `#inverse` | same | 4.62M +/-2.0% | 78.9k +/-5.1% | 58.58x | 1.0 | 26.0 |  |
| Linear algebra | `#invert!` | only | 9.59M +/-2.1% | - | - | 0.0 | - | in-place; Matrix has no in-place API |
| Linear algebra | `#determinant` | same | 16.43M +/-9.8% | 1.75M +/-12.8% | 9.37x | 0.0 | 0.0 |  |
| Value / conversion | `#to_a` | same | 5.27M +/-2.5% | 1.60M +/-5.6% | 3.29x | 1.0 | 4.0 | CGLM column-major flat; Matrix row-major flat |
| Value / conversion | `#to_columns` | equiv | 3.86M +/-6.9% | 252.2k +/-6.8% | 15.32x | 4.0 | 11.0 | Matrix: column_vectors.map(&:to_a) |
| Value / conversion | `#to_bytes` | only | 8.74M +/-3.3% | - | - | 1.0 | - | column-major float32 bytes; no Matrix buffer API |
| Value / conversion | `#write_into` | only | 13.84M +/-7.8% | - | - | 0.0 | - | writes column-major float32 bytes at offset 16 |
| Value / conversion | `#==` | same | 13.12M +/-9.0% | 1.13M +/-2.5% | 11.63x | 0.0 | 4.0 |  |
| Value / conversion | `#eql?` | same | 12.86M +/-6.5% | 1.11M +/-2.3% | 11.56x | 0.0 | 4.0 |  |
| Value / conversion | `#hash` | same | 8.85M +/-5.3% | 1.55M +/-1.3% | 5.70x | 1.0 | 0.0 |  |
| Value / conversion | `#inspect` | same | 154.8k +/-4.0% | 169.8k +/-0.5% | 0.91x | 18.0 | 14.0 |  |
| Value / conversion | `#to_s` | same | 159.5k +/-6.0% | 140.0k +/-2.7% | 1.14x | 18.0 | 37.0 | CGLM #to_s aliases #inspect |
| Value / conversion | `#dup` | same | 4.01M +/-3.6% | 1.17M +/-4.4% | 3.42x | 1.0 | 5.0 |  |
| Quaternion conversion | `.from_quat(quat)` | only | 5.15M +/-3.8% | - | - | 1.0 | - | Matrix has no quaternion type |
| Quaternion conversion | `#to_quat` | only | 5.56M +/-2.4% | - | - | 1.0 | - | Matrix has no quaternion type |

## CGLM::Mat4

| Group | API | Mode | cglm i/s | Matrix i/s | cglm/Matrix | allocs cglm | allocs Matrix | Note |
|---|---|---|---:|---:|---:|---:|---:|---|
| Construction | `.identity` | same | 5.22M +/-3.6% | 578.7k +/-6.1% | 9.03x | 1.0 | 8.0 |  |
| Construction | `.zero` | same | 5.22M +/-5.0% | 676.8k +/-5.4% | 7.72x | 1.0 | 6.0 |  |
| Construction | `.new(columns)` | same | 3.91M +/-3.4% | 466.4k +/-6.3% | 8.38x | 1.0 | 7.0 | Matrix: Matrix.columns(cols) |
| Construction | `.[] (columns)` | same | 2.65M +/-6.3% | 486.3k +/-4.1% | 5.45x | 2.0 | 7.0 | Matrix: Matrix.columns(cols) |
| Construction | `.new(flat)` | only | 4.14M +/-1.0% | - | - | 1.0 | - | column-major flat input; Matrix constructors are row-major |
| Construction | `.new(other)` | equiv | 4.71M +/-10.4% | 717.7k +/-3.1% | 6.56x | 1.0 | 6.0 | Matrix: #dup |
| Components | `#[]` | same | 11.42M +/-14.5% | 8.19M +/-9.0% | 1.39x | 0.0 | 0.0 |  |
| Components | `#[]=` | same | 12.17M +/-14.8% | 958.5k +/-15.5% | 12.70x | 0.0 | 0.0 |  |
| Arithmetic | `#* (matrix)` | same | 4.53M +/-3.3% | 83.0k +/-14.9% | 54.58x | 1.0 | 11.0 |  |
| Arithmetic | `#* (vector)` | same | 4.94M +/-1.4% | 156.0k +/-3.2% | 31.68x | 1.0 | 17.0 | Matrix: m * Vector4 (CGLM also has #transform_vec4) |
| Arithmetic | `.multiply(a, b)` | only | 4.76M +/-3.0% | - | - | 1.0 | - | allocates result; no Matrix out-parameter API |
| Arithmetic | `.multiply(a, b, out)` | only | 12.76M +/-14.5% | - | - | 0.0 | - | writes into supplied Mat; zero allocation |
| Arithmetic | `#multiply!` | only | 16.47M +/-10.8% | - | - | 0.0 | - | in-place; Matrix has no in-place API |
| Linear algebra | `#transpose` | same | 5.21M +/-1.7% | 1.20M +/-8.7% | 4.35x | 1.0 | 6.0 |  |
| Linear algebra | `#transpose!` | only | 16.52M +/-10.4% | - | - | 0.0 | - | in-place; Matrix has no in-place API |
| Linear algebra | `#inverse` | same | 4.46M +/-3.2% | 35.5k +/-9.3% | 125.70x | 1.0 | 50.0 |  |
| Linear algebra | `#invert!` | only | 12.77M +/-4.4% | - | - | 0.0 | - | in-place; Matrix has no in-place API |
| Linear algebra | `#determinant` | same | 13.29M +/-7.0% | 436.8k +/-2.5% | 30.43x | 0.0 | 11.0 |  |
| Value / conversion | `#to_a` | same | 3.90M +/-3.3% | 905.0k +/-2.2% | 4.31x | 1.0 | 5.0 | CGLM column-major flat; Matrix row-major flat |
| Value / conversion | `#to_columns` | equiv | 2.45M +/-1.1% | 190.1k +/-6.9% | 12.88x | 5.0 | 14.0 | Matrix: column_vectors.map(&:to_a) |
| Value / conversion | `#to_bytes` | only | 7.41M +/-4.9% | - | - | 1.0 | - | column-major float32 bytes; no Matrix buffer API |
| Value / conversion | `#write_into` | only | 14.01M +/-1.8% | - | - | 0.0 | - | writes column-major float32 bytes at offset 16 |
| Value / conversion | `#==` | same | 12.20M +/-9.8% | 918.2k +/-0.8% | 13.28x | 0.0 | 5.0 |  |
| Value / conversion | `#eql?` | same | 14.44M +/-7.8% | 949.9k +/-1.2% | 15.20x | 0.0 | 5.0 |  |
| Value / conversion | `#hash` | same | 7.77M +/-3.9% | 1.18M +/-1.4% | 6.56x | 1.0 | 0.0 |  |
| Value / conversion | `#inspect` | same | 135.6k +/-1.9% | 139.7k +/-2.2% | 0.97x | 27.0 | 22.0 |  |
| Value / conversion | `#to_s` | same | 134.2k +/-1.8% | 118.0k +/-3.3% | 1.14x | 27.0 | 51.0 | CGLM #to_s aliases #inspect |
| Value / conversion | `#dup` | same | 3.85M +/-2.3% | 716.7k +/-1.7% | 5.37x | 1.0 | 6.0 |  |
| Quaternion conversion | `.from_quat(quat)` | only | 4.96M +/-2.5% | - | - | 1.0 | - | Matrix has no quaternion type |
| Quaternion conversion | `#to_quat` | only | 5.44M +/-2.3% | - | - | 1.0 | - | Matrix has no quaternion type |
| 3D helpers | `.translation(x, y, z)` | equiv | 4.50M +/-3.4% | 197.2k +/-13.6% | 22.80x | 1.0 | 8.0 | Matrix: Matrix.identity(4) + 3 []= writes |
| 3D helpers | `.scaling(x, y, z)` | equiv | 4.53M +/-2.1% | 630.2k +/-12.5% | 7.19x | 1.0 | 7.0 | Matrix: Matrix.diagonal(x, y, z, 1.0) |
| 3D helpers | `.scaling(scalar)` | equiv | 4.84M +/-0.8% | 533.7k +/-3.2% | 9.07x | 1.0 | 8.0 | Matrix: Matrix.scalar(4, s) |
| 3D helpers | `.rotation_x(radians)` | equiv | 5.05M +/-3.6% | 361.5k +/-4.1% | 13.97x | 1.0 | 11.0 | Matrix: hand-built Matrix.rows with cos/sin |
| 3D helpers | `.rotation_y(radians)` | equiv | 4.68M +/-0.9% | 382.5k +/-6.2% | 12.23x | 1.0 | 11.0 | Matrix: hand-built Matrix.rows with cos/sin |
| 3D helpers | `.rotation_z(radians)` | equiv | 4.98M +/-3.6% | 379.1k +/-6.6% | 13.15x | 1.0 | 11.0 | Matrix: hand-built Matrix.rows with cos/sin |
| 3D helpers | `.rotation(axis, radians)` | only | 4.73M +/-2.9% | - | - | 1.0 | - | axis-angle; no Matrix factory |
| 3D helpers | `.look_at(eye, center, up)` | only | 4.39M +/-2.8% | - | - | 1.0 | - | camera helper; no Matrix equivalent |
| 3D helpers | `.perspective(fovy, aspect, near, far)` | only | 4.06M +/-4.4% | - | - | 1.0 | - | projection helper; no Matrix equivalent |
| 3D helpers | `.orthographic(l, r, b, t, n, f)` | only | 4.30M +/-3.2% | - | - | 1.0 | - | projection helper; no Matrix equivalent |
| 3D helpers | `#transform_point` | equiv | 5.76M +/-2.4% | 151.0k +/-2.3% | 38.13x | 1.0 | 21.0 | Matrix: m * Vector[x, y, z, 1.0], drop w |
| 3D helpers | `#transform_direction` | equiv | 5.45M +/-6.4% | 153.5k +/-15.6% | 35.48x | 1.0 | 22.0 | Matrix: m * Vector[x, y, z, 0.0], drop w |
| 3D helpers | `#transform_points (256 points)` | equiv | 35.0k +/-0.8% | 594.0 +/-4.4% | 58.95x | 257.0 | 5631.0 | Matrix: map with Vector4 multiply + new Vector3 |
| 3D helpers | `#transform_points! (256 points)` | equiv | 1.14M +/-1.1% | 478.6 +/-5.2% | 2379.46x | 0.0 | 5633.6 | Matrix: map! replaces with new Vectors; rotation used to keep values bounded |

## CGLM::Quat

| Group | API | Mode | cglm i/s | Matrix i/s | cglm/Matrix | allocs cglm | allocs Matrix | Note |
|---|---|---|---:|---:|---:|---:|---:|---|
| Construction | `.new(x, y, z, w)` | only | 4.84M +/-6.8% | - | - | 1.0 | - |  |
| Construction | `.[]` | only | 4.04M +/-2.3% | - | - | 1.0 | - |  |
| Construction | `.new(array)` | only | 4.95M +/-1.6% | - | - | 1.0 | - |  |
| Construction | `.new(other)` | only | 5.14M +/-5.5% | - | - | 1.0 | - |  |
| Construction | `.identity` | only | 4.53M +/-0.9% | - | - | 1.0 | - |  |
| Construction | `.from_xyzw(x, y, z, w)` | only | 4.23M +/-4.4% | - | - | 1.0 | - |  |
| Construction | `.from_axis_angle(axis, radians)` | only | 5.08M +/-4.5% | - | - | 1.0 | - |  |
| Construction | `.from_euler(x, y, z)` | only | 4.57M +/-7.1% | - | - | 1.0 | - |  |
| Construction | `.from_basis(x, y, z)` | only | 4.86M +/-5.1% | - | - | 1.0 | - |  |
| Construction | `.from_mat4(mat4)` | only | 5.35M +/-5.7% | - | - | 1.0 | - |  |
| Construction | `.from_mat3(mat3)` | only | 5.22M +/-5.4% | - | - | 1.0 | - |  |
| Components | `#x` | only | 17.28M +/-9.9% | - | - | 0.0 | - |  |
| Components | `#y` | only | 14.19M +/-6.3% | - | - | 0.0 | - |  |
| Components | `#z` | only | 15.28M +/-6.0% | - | - | 0.0 | - |  |
| Components | `#w` | only | 15.29M +/-0.9% | - | - | 0.0 | - |  |
| Components | `#x=` | only | 11.47M +/-9.4% | - | - | 0.0 | - |  |
| Components | `#y=` | only | 13.13M +/-17.5% | - | - | 0.0 | - |  |
| Components | `#z=` | only | 12.77M +/-10.3% | - | - | 0.0 | - |  |
| Components | `#w=` | only | 14.03M +/-4.6% | - | - | 0.0 | - |  |
| Components | `#[]` | only | 13.77M +/-13.0% | - | - | 0.0 | - |  |
| Components | `#[]=` | only | 10.44M +/-5.4% | - | - | 0.0 | - |  |
| Value / conversion | `#to_a` | only | 7.90M +/-4.3% | - | - | 1.0 | - |  |
| Value / conversion | `#to_bytes` | only | 9.53M +/-2.0% | - | - | 1.0 | - |  |
| Value / conversion | `#write_into` | only | 11.88M +/-0.9% | - | - | 0.0 | - |  |
| Value / conversion | `#==` | only | 11.79M +/-2.1% | - | - | 0.0 | - |  |
| Value / conversion | `#eql?` | only | 13.34M +/-3.5% | - | - | 0.0 | - |  |
| Value / conversion | `#hash` | only | 8.88M +/-7.2% | - | - | 1.0 | - |  |
| Value / conversion | `#inspect` | only | 995.7k +/-3.6% | - | - | 1.0 | - |  |
| Value / conversion | `#to_s` | only | 991.8k +/-2.9% | - | - | 1.0 | - |  |
| Value / conversion | `#dup` | only | 4.25M +/-3.0% | - | - | 1.0 | - |  |
| Rotation / math | `#* (Quat)` | only | 5.29M +/-1.6% | - | - | 1.0 | - |  |
| Rotation / math | `#* (Vec3)` | only | 5.27M +/-3.6% | - | - | 1.0 | - |  |
| Rotation / math | `#rotate` | only | 5.34M +/-0.8% | - | - | 1.0 | - |  |
| Rotation / math | `#rotate!` | only | 13.21M +/-9.1% | - | - | 0.0 | - |  |
| Rotation / math | `#conjugate` | only | 5.73M +/-2.9% | - | - | 1.0 | - |  |
| Rotation / math | `#conjugate!` | only | 16.14M +/-14.1% | - | - | 0.0 | - |  |
| Rotation / math | `#inverse` | only | 5.43M +/-5.1% | - | - | 1.0 | - |  |
| Rotation / math | `#invert!` | only | 16.16M +/-1.9% | - | - | 0.0 | - |  |
| Rotation / math | `#dot` | only | 14.96M +/-8.1% | - | - | 0.0 | - |  |
| Rotation / math | `#length` | only | 13.75M +/-5.8% | - | - | 0.0 | - |  |
| Rotation / math | `#length_squared` | only | 16.02M +/-8.9% | - | - | 0.0 | - |  |
| Rotation / math | `#normalize` | only | 5.51M +/-3.9% | - | - | 1.0 | - |  |
| Rotation / math | `#normalize!` | only | 14.40M +/-5.2% | - | - | 0.0 | - |  |
| Rotation / math | `#lerp` | only | 5.20M +/-4.9% | - | - | 1.0 | - |  |
| Rotation / math | `#nlerp` | only | 5.15M +/-2.9% | - | - | 1.0 | - |  |
| Rotation / math | `#slerp` | only | 4.82M +/-4.3% | - | - | 1.0 | - |  |
| Rotation / math | `#same_rotation?` | only | 12.36M +/-5.3% | - | - | 0.0 | - |  |
| Rotation / math | `#to_mat4` | only | 4.89M +/-1.6% | - | - | 1.0 | - |  |
| Rotation / math | `#to_mat3` | only | 5.25M +/-2.7% | - | - | 1.0 | - |  |
| Rotation / math | `#to_euler` | only | 4.88M +/-1.8% | - | - | 1.0 | - |  |
| Rotation / math | `#basis` | only | 2.19M +/-0.7% | - | - | 4.0 | - |  |

