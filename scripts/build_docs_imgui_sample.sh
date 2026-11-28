#!/usr/bin/env bash
set -euo pipefail
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
IMG="${ROOT_DIR}/build/_deps/imgui-src"
IMN="${ROOT_DIR}/build/_deps/imnodes-src"
OUT="${ROOT_DIR}/docs/assets/imgui-sample/cvhub_imgui_sample.js"
export EM_CACHE="${ROOT_DIR}/build/emscripten-cache"
mkdir -p "${EM_CACHE}"
SRC="${ROOT_DIR}/docs/assets/imgui-sample/cvhub_imgui_sample.cpp"

if ! command -v em++ >/dev/null 2>&1; then
  echo "em++ not found. Install Emscripten first." >&2
  exit 1
fi
if [[ ! -f "${IMG}/imgui.cpp" || ! -f "${IMN}/imnodes.cpp" ]]; then
  echo "Dear ImGui/imnodes sources were not found under build/_deps. Run the normal CMake configure first." >&2
  exit 1
fi

em++ -std=c++20 -O2 \
  "${SRC}" \
  "${IMG}/imgui.cpp" \
  "${IMG}/imgui_draw.cpp" \
  "${IMG}/imgui_tables.cpp" \
  "${IMG}/imgui_widgets.cpp" \
  "${IMG}/backends/imgui_impl_glfw.cpp" \
  "${IMG}/backends/imgui_impl_opengl3.cpp" \
  "${IMN}/imnodes.cpp" \
  -I"${IMG}" -I"${IMG}/backends" -I"${IMN}" \
  -s USE_GLFW=3 \
  -s MIN_WEBGL_VERSION=2 \
  -s MAX_WEBGL_VERSION=2 \
  -s ALLOW_MEMORY_GROWTH=1 \
  -s NO_EXIT_RUNTIME=1 \
  -s ASSERTIONS=0 \
  -o "${OUT}"
