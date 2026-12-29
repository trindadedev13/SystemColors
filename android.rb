#!/usr/bin/env ruby
# Builds the native library with the NDK. vapk calls it (see project.yml).
require "fileutils"

arch = ENV["ARCH"] || "arm64-v8a"
build_dir = ".build/#{arch}"

ndk = ENV["ANDROID_NDK_HOME"] || ENV["NDK_HOME"]
abort("error: set ANDROID_NDK_HOME to the NDK folder") if ndk.nil? || ndk.empty?

system("cmake", "-B", build_dir, "-S", ".",
       "-DCMAKE_TOOLCHAIN_FILE=#{ndk}/build/cmake/android.toolchain.cmake",
       "-DANDROID_ABI=#{arch}",
       "-DANDROID_PLATFORM=android-31",
       "-DCMAKE_BUILD_TYPE=#{ENV["BUILD_TYPE"] || "Release"}",
       "-DCMAKE_EXPORT_COMPILE_COMMANDS=TRUE") or abort("cmake configure failed")

# for clangd
FileUtils.cp("#{build_dir}/compile_commands.json", ".")

system("cmake", "--build", build_dir, "--parallel") or abort("build failed")
