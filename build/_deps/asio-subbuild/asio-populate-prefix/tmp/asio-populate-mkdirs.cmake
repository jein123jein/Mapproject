# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION 3.5)

file(MAKE_DIRECTORY
  "E:/C++/data_structure/mapproject/build/_deps/asio-src"
  "E:/C++/data_structure/mapproject/build/_deps/asio-build"
  "E:/C++/data_structure/mapproject/build/_deps/asio-subbuild/asio-populate-prefix"
  "E:/C++/data_structure/mapproject/build/_deps/asio-subbuild/asio-populate-prefix/tmp"
  "E:/C++/data_structure/mapproject/build/_deps/asio-subbuild/asio-populate-prefix/src/asio-populate-stamp"
  "E:/C++/data_structure/mapproject/build/_deps/asio-subbuild/asio-populate-prefix/src"
  "E:/C++/data_structure/mapproject/build/_deps/asio-subbuild/asio-populate-prefix/src/asio-populate-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "E:/C++/data_structure/mapproject/build/_deps/asio-subbuild/asio-populate-prefix/src/asio-populate-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "E:/C++/data_structure/mapproject/build/_deps/asio-subbuild/asio-populate-prefix/src/asio-populate-stamp${cfgdir}") # cfgdir has leading slash
endif()
