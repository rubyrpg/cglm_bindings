# frozen_string_literal: true

$LOAD_PATH.unshift File.expand_path("../lib", __dir__)

require "cglm_bindings"

module CGLMSpecHelpers
  def expect_vec(actual, expected, tolerance: 1e-5)
    actual_values = actual.to_a
    expected_values = expected.respond_to?(:to_a) ? expected.to_a : expected
    expect(actual_values.length).to eq(expected_values.length)
    actual_values.zip(expected_values).each do |a, e|
      expect(a).to be_within(tolerance).of(e)
    end
  end

  def expect_mat(actual, expected, tolerance: 1e-5)
    actual_values = actual.to_a
    expected_values = expected.respond_to?(:to_a) ? expected.to_a : expected
    expected_values = expected_values.flatten(1) if expected_values.first.is_a?(Array)
    expect(actual_values.length).to eq(expected_values.length)
    actual_values.zip(expected_values).each do |a, e|
      expect(a).to be_within(tolerance).of(e)
    end
  end
end

RSpec.configure do |config|
  config.include CGLMSpecHelpers
end
