# Compiler options for the Hardened CTIDH fork.
# Keep this repo self-contained when the upstream helper directory is absent.

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -std=gnu99 -mavx2 -madx -Wall -Wextra -Wpedantic")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=gnu++17 -mavx2 -madx -Wall -Wextra -Wpedantic")
