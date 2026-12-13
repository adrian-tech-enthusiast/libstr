#!/bin/bash
#
# @file release.sh
# @brief Script to build the release files: the shared and static libraries.
#
# This script builds the shared and static libraries into bin/, without the test
# application, so the release workflow can attach them to a GitHub release. The
# release workflow sets MARCH to the portable target x86-64-v2 before running it,
# so the files run on any CPU at that level or later, not only on the one that
# built them.
#
# @usage
# Run this script from the root of your project:
#   MARCH=x86-64-v2 .github/release.sh;
#
# Global settings:
# - BASE_NAME: Base name for the project.
# - PROJECT_PATH: Root path of the project.
# - LIBRARY_DEPENDENCIES: Dependencies for the libraries.
# - LIBRARY_CODE_SEARCH_PATHS: Search paths for the library code.
# - BASE_BUILD_PATH: Base build directory.
# - LIBRARY_BUILD_PATH: Build directory for the libraries.
# - BIN_PATH: Output directory for binaries.

# Determine the directory of the script
SCRIPT_DIR=$(dirname "$(readlink -f "$0")");
# Load helper functions
source "$SCRIPT_DIR/helper.sh";

# Global Settings.
BASE_NAME='libstr';   # Base name for the project.
PROJECT_PATH=$(pwd);  # Root path of the project.

# Dependencies for the libraries (add as needed).
LIBRARY_DEPENDENCIES='';

# Search paths for the library code.
LIBRARY_CODE_SEARCH_PATHS="$PROJECT_PATH/include $PROJECT_PATH/src";

# Build paths.
BASE_BUILD_PATH="$PROJECT_PATH/build";
LIBRARY_BUILD_PATH="$BASE_BUILD_PATH/library";

# Output paths.
BIN_PATH="$PROJECT_PATH/bin";

# Clean up build directory before starting the build.
clean_directory "$BASE_BUILD_PATH";

# Make sure the output directory exists.
mkdir -p "$BIN_PATH";

# Create shared and static libraries.
library_files_to_compile=$(get_files_to_compile "$LIBRARY_CODE_SEARCH_PATHS");
create_libraries "$library_files_to_compile" $LIBRARY_BUILD_PATH $BASE_NAME "$LIBRARY_DEPENDENCIES" $BIN_PATH;

# Clean precompiled header files from the project directories.
clean_project_precompiled_headers "$PROJECT_PATH" > /dev/null;
