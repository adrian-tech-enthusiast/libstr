#!/bin/bash
#
# @file static-analysis.sh
# @brief Script to build the project with gcc's static analyzer.
#
# This script compiles the library and its test app with gcc's static
# analyzer, -fanalyzer. The build flags already carry -Werror, so every
# analyzer report turns into a build error and the script fails while any
# report stands: a library ships with the analyzer reporting nothing.
#
# @usage
# Run this script from the root of your project:
#   .github/static-analysis.sh;
#
# Global settings:
# - BASE_NAME: Base name for the project.
# - PROJECT_PATH: Root path of the project.
# - MARCH: The gcc -march target.
# - ANALYZER_FLAGS: The static analyzer to build with.
# - CODE_SEARCH_PATHS: Search paths for the library and test code.
# - BUILD_PATH: Build directory for this job.

# Determine the directory of the script.
SCRIPT_DIR=$(dirname "$(readlink -f "$0")");
# Root path of the project.
PROJECT_PATH=$(dirname "$SCRIPT_DIR");

# Global settings.
BASE_NAME='libstr';   # Base name for the project.
MARCH=${MARCH:-x86-64-v2};   # The gcc -march target; portable, so the run does not depend on the machine's CPU. Set before sourcing helper.sh, whose default is native.
ANALYZER_FLAGS='-fanalyzer';   # The static analyzer to build with.

# Search paths for library and test code.
CODE_SEARCH_PATHS="$PROJECT_PATH/include $PROJECT_PATH/src $PROJECT_PATH/tests";

# Build path for this job.
BUILD_PATH="$PROJECT_PATH/build/analyzer";

# Load helper functions.
source "$SCRIPT_DIR/helper.sh";

# Clean up the build directory before the build.
clean_directory "$BUILD_PATH";

# Get the list of code files to compile.
files_to_compile=$(get_files_to_compile "$CODE_SEARCH_PATHS");

# Go to the build path, so the -save-temps files stay inside it.
cd "$BUILD_PATH" || exit;

# Compile the library and the test app with the static analyzer.
gcc -O3 -march="$MARCH" -ffp-contract=off -g -fpic -save-temps -Wall -Werror -pedantic-errors -std=c11 $FAMILY_WARNING_FLAGS $ANALYZER_FLAGS -o "$BASE_NAME.app" $files_to_compile;
if [ $? -ne 0 ]; then
  echo "Static Analysis Compile Failed!";
  exit 1;
fi
