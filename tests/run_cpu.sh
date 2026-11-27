#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
build_dir=$(mktemp -d /tmp/ofxGameLUT-cpu.XXXXXX)
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -g -Isrc src/ofxGameLUTData.cpp tests/test_data.cpp -o "$build_dir/test-data"
"$build_dir/test-data"
