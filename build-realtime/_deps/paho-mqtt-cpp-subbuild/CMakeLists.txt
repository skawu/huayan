# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION 3.22.1)

# We name the project and the target for the ExternalProject_Add() call
# to something that will highlight to the user what we are working on if
# something goes wrong and an error message is produced.

project(paho-mqtt-cpp-populate NONE)



include(ExternalProject)
ExternalProject_Add(paho-mqtt-cpp-populate
                     "UPDATE_DISCONNECTED" "False" "URL" "file:///tmp/paho-cpp.tar.gz"
                    SOURCE_DIR          "/home/hdzk/workspace/scada/huayan/build-realtime/_deps/paho-mqtt-cpp-src"
                    BINARY_DIR          "/home/hdzk/workspace/scada/huayan/build-realtime/_deps/paho-mqtt-cpp-build"
                    CONFIGURE_COMMAND   ""
                    BUILD_COMMAND       ""
                    INSTALL_COMMAND     ""
                    TEST_COMMAND        ""
                    USES_TERMINAL_DOWNLOAD  YES
                    USES_TERMINAL_UPDATE    YES
)


