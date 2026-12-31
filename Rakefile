# frozen_string_literal: true

require "bundler/gem_tasks"
require "rake/extensiontask"
require "rspec/core/rake_task"

GEMSPEC = Gem::Specification.load("cglm_bindings.gemspec")

Rake::ExtensionTask.new("cglm_native", GEMSPEC) do |ext|
  ext.lib_dir = "lib"
end

RSpec::Core::RakeTask.new(:spec)

task spec: :compile
task default: :spec
