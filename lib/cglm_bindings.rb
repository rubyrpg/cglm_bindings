# frozen_string_literal: true

require_relative "cglm_bindings/version"
require "cglm_native"

# CGLM::Vec2/3/4, CGLM::Mat2/3/4 and CGLM::Quat are defined by the native
# extension. They hold CGLM's data structures inline (no per-object native
# allocation), use float32, and follow CGLM's OpenGL conventions: column-major
# matrices and column-vector multiplication (M * v).
module CGLM
end
