#!/bin/bash
#
# @file valgrind-tests.sh
# @brief Script to build the test app without the sanitizers and run it under Valgrind.
#
# This script compiles the library and its test app without the sanitizers,
# for the portable target -march=x86-64-v2, because Valgrind cannot handle
# every -march=native instruction. It then runs the test app under Valgrind's
# Memcheck, and fails on any Memcheck error, including definite and indirect
# leaks and reads of uninitialized memory.
#
# @usage
# Run this script from the root of your project:
#   .github/valgrind-tests.sh;
#
# Global settings:
# - BASE_NAME: Base name for the project.
# - PROJECT_PATH: Root path of the project.
# - MARCH: The gcc -march target; Valgrind needs the portable one.
# - VALGRIND_FLAGS: Fail on any error, report every leak kind, and track where
#   uninitialized values come from.
# - CODE_SEARCH_PATHS: Search paths for the library and test code.
# - BUILD_PATH: Build directory for this job.

# Determine the directory of the script.
SCRIPT_DIR=$(dirname "$(readlink -f "$0")");
# Root path of the project.
PROJECT_PATH=$(dirname "$SCRIPT_DIR");

# Global settings.
BASE_NAME='libstr';   # Base name for the project.
MARCH=${MARCH:-x86-64-v2};   # The gcc -march target; Valgrind needs the portable one. Set before sourcing helper.sh, whose default is native.
VALGRIND_FLAGS='--error-exitcode=1 --leak-check=full --errors-for-leak-kinds=definite,indirect --track-origins=yes';   # Fail on any error; report definite and indirect leaks.

# Search paths for library and test code.
CODE_SEARCH_PATHS="$PROJECT_PATH/include $PROJECT_PATH/src $PROJECT_PATH/tests";

# Build path for this job.
BUILD_PATH="$PROJECT_PATH/build/valgrind";

# Load helper functions.
source "$SCRIPT_DIR/helper.sh";

# Clean up the build directory before the build.
clean_directory "$BUILD_PATH";

# Get the list of code files to compile.
files_to_compile=$(get_files_to_compile "$CODE_SEARCH_PATHS");

# Go to the build path, so the -save-temps files stay inside it.
cd "$BUILD_PATH" || exit;

# Compile the library and the test app, without the sanitizers. The app wraps
# malloc and realloc (-Wl,--wrap=malloc -Wl,--wrap=realloc) and defines
# LIBSTR_TEST_MALLOC_WRAPPER, so the allocation failure tests run here too,
# and Memcheck sees any leak on their failure paths (issues #14 and #15);
# see tests/malloc_wrapper.c.
gcc -O3 -march="$MARCH" -ffp-contract=off -g -fpic -save-temps -Wall -Werror -pedantic-errors -std=c11 $FAMILY_WARNING_FLAGS -DLIBSTR_TEST_MALLOC_WRAPPER -Wl,--wrap=malloc -Wl,--wrap=realloc -o "$BASE_NAME.app" $files_to_compile;
if [ $? -ne 0 ]; then
  echo "Valgrind Compile Failed!";
  exit 1;
fi

# Run the test app under Valgrind's Memcheck.
valgrind $VALGRIND_FLAGS "$BUILD_PATH/$BASE_NAME.app";
if [ $? -ne 0 ]; then
  echo "Valgrind Tests Failed!";
  exit 1;
fi
