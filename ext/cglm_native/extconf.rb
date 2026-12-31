# frozen_string_literal: true

require "mkmf"

# CGLM is vendored under vendor/cglm (v0.9.7). Its math functions are mostly
# CGLM_INLINE in the headers, so we compile our own extension sources and pull
# the headers in directly.
$srcs = %w[cglm_native.c vec.c mat.c quat.c]
$INCFLAGS << " -I$(srcdir)/../../vendor/cglm/include"

$CFLAGS << " -O3" unless $CFLAGS.include?("-O")
$CFLAGS << " -DNDEBUG"

case RUBY_PLATFORM
when /mswin/
  $CFLAGS << " /std:c11"
else
  $CFLAGS << " -std=gnu11"
end

create_makefile("cglm_native")
