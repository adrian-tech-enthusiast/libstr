#!/bin/bash
#
# @file sanitizer-tests.sh
# @brief Script to build the test app with the sanitizers and run it.
#
# This script compiles the library and its test app with AddressSanitizer,
# UBSan and LeakSanitizer, and runs the test app. LeakSanitizer runs
# automatically at exit with AddressSanitizer. The script fails on any
# sanitizer finding or on any test failure.
#
# @usage
# Run this script from the root of your project:
#   .github/sanitizer-tests.sh;
#
# Global settings:
# - BASE_NAME: Base name for the project.
# - PROJECT_PATH: Root path of the project.
# - MARCH: The gcc -march target.
# - SANITIZER_FLAGS: The sanitizers to build with; LeakSanitizer runs at exit
#   with AddressSanitizer, and -fno-sanitize-recover=all turns every finding
#   into a failure.
# - CODE_SEARCH_PATHS: Search paths for the library and test code.
# - BUILD_PATH: Build directory for this job.

# Determine the directory of the script.
SCRIPT_DIR=$(dirname "$(readlink -f "$0")");
# Root path of the project.
PROJECT_PATH=$(dirname "$SCRIPT_DIR");

# Global settings.
BASE_NAME='libstr';   # Base name for the project.
MARCH=${MARCH:-x86-64-v2};   # The gcc -march target; portable, so the run does not depend on the machine's CPU. Set before sourcing helper.sh, whose default is native.
SANITIZER_FLAGS='-fsanitize=address,undefined -fno-sanitize-recover=all';   # The sanitizers to build with.

# Search paths for library and test code.
CODE_SEARCH_PATHS="$PROJECT_PATH/include $PROJECT_PATH/src $PROJECT_PATH/tests";

# Build path for this job.
BUILD_PATH="$PROJECT_PATH/build/sanitizers";

# Load helper functions.
source "$SCRIPT_DIR/helper.sh";

# Clean up the build directory before the build.
clean_directory "$BUILD_PATH";

# Get the list of code files to compile.
files_to_compile=$(get_files_to_compile "$CODE_SEARCH_PATHS");

# Go to the build path, so the -save-temps files stay inside it.
cd "$BUILD_PATH" || exit;

# Compile the library and the test app with the sanitizers. The app wraps
# malloc and realloc (-Wl,--wrap=malloc -Wl,--wrap=realloc) and defines
# LIBSTR_TEST_MALLOC_WRAPPER, so the allocation failure tests run here too,
# and LeakSanitizer sees any leak on their failure paths (issues #14 and
# #15); see tests/malloc_wrapper.c.
gcc -O3 -march="$MARCH" -ffp-contract=off -g -fpic -save-temps -Wall -Werror -pedantic-errors -std=c11 $FAMILY_WARNING_FLAGS $SANITIZER_FLAGS -DLIBSTR_TEST_MALLOC_WRAPPER -Wl,--wrap=malloc -Wl,--wrap=realloc -o "$BASE_NAME.app" $files_to_compile;
if [ $? -ne 0 ]; then
  echo "Sanitizer Compile Failed!";
  exit 1;
fi

# Run the test app under the sanitizers.
"$BUILD_PATH/$BASE_NAME.app";
if [ $? -ne 0 ]; then
  echo "Sanitizer Tests Failed!";
  exit 1;
fi
