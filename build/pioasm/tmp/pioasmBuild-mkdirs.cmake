# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION 3.5)

file(MAKE_DIRECTORY
  "/home/kat/Desktop/vpet/lib/pico_sdk/tools/pioasm"
  "/home/kat/Desktop/vpet/build/pioasm"
  "/home/kat/Desktop/vpet/build/pioasm-install"
  "/home/kat/Desktop/vpet/build/pioasm/tmp"
  "/home/kat/Desktop/vpet/build/pioasm/src/pioasmBuild-stamp"
  "/home/kat/Desktop/vpet/build/pioasm/src"
  "/home/kat/Desktop/vpet/build/pioasm/src/pioasmBuild-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "/home/kat/Desktop/vpet/build/pioasm/src/pioasmBuild-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "/home/kat/Desktop/vpet/build/pioasm/src/pioasmBuild-stamp${cfgdir}") # cfgdir has leading slash
endif()
