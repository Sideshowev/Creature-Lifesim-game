#!/bin/sh
# Builds the simulation core and SimCheck with g++ or clang++, without Unreal,
# then runs the checks. Anything after the script's name is passed on:
#   ./run-checks.sh --full
#   ./run-checks.sh --only word
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
SOURCE=$(dirname "$HERE")
PROJECT=$(dirname "$SOURCE")
OUT="$PROJECT/Intermediate/SimCheck"
mkdir -p "$OUT"
${CXX:-g++} -std=c++20 -O2 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror \
	-I"$SOURCE/SimCore/Public" "$SOURCE"/SimCore/Private/*.cpp "$HERE"/*.cpp -o "$OUT/SimCheck"
case " $* " in
	*" --out "*|*" --no-files "*) exec "$OUT/SimCheck" "$@" ;;
	*) exec "$OUT/SimCheck" "$@" --out "$OUT/output" ;;
esac
