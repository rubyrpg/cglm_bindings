# frozen_string_literal: true

require_relative "lib/cglm_bindings/version"

Gem::Specification.new do |spec|
  spec.name          = "cglm_bindings"
  spec.version       = CGLM::VERSION
  spec.authors       = ["Max Hatfull"]
  spec.email         = ["max.hatfull@gmail.com"]
  spec.summary       = "Ruby bindings for CGLM, the C OpenGL math library"
  spec.description   = "Native Ruby bindings for CGLM: inline Vec2/3/4, Mat2/3/4 and Quat types for fast OpenGL math"
  spec.files         = Dir[
    "ext/**/*.{rb,c,h}",
    "lib/**/*.rb",
    "vendor/cglm/include/**/*.h",
    "vendor/cglm/LICENSE",
    "vendor/cglm/VERSION",
    "README.md",
    "LICENSE",
    "THIRD_PARTY_NOTICES.md"
  ]
  spec.extensions    = ["ext/cglm_native/extconf.rb"]
  spec.homepage      = "https://github.com/rubyrpg/cglm_bindings"
  spec.license       = "MIT"
  spec.required_ruby_version = ">= 3.3.1"
  spec.require_paths = ["lib"]
  spec.metadata      = {
    "homepage_uri"    => spec.homepage,
    "source_code_uri" => spec.homepage,
    "bug_tracker_uri" => "#{spec.homepage}/issues"
  }
end
