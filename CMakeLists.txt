cmake_minimum_required(VERSION 3.20)
project(PhotonMap LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# エンジンの場所。別の場所に置いているときは -DTE_DIR=... で指定する
set(TE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../TentativeEngine" CACHE PATH "TentativeEngine のフォルダ")
if(NOT EXISTS "${TE_DIR}/src/Core/JobSystem.cpp")
    message(FATAL_ERROR "TentativeEngine が見つかりません: ${TE_DIR}")
endif()

# エンジン全体をビルドすると RHI や assimp まで付いてくるので、使う部品だけを直接取り込む。
# 数学と乱数はヘッダーだけなので、コンパイルが要るのは JobSystem.cpp だけ
add_executable(PhotonMap
    src/main.cpp
    src/Image.hpp
    src/Image.cpp
    src/Renderer.hpp
    src/Renderer.cpp
    src/Scene.hpp
    src/Scene.cpp
    src/Shapes.hpp
    src/Shapes.cpp
    src/Scatter.hpp
    src/Scatter.cpp
    src/PhotonMap.hpp
    src/PhotonMap.cpp
    "${TE_DIR}/src/Core/JobSystem.cpp"
)
target_include_directories(PhotonMap PRIVATE src "${TE_DIR}/src")

# 画像は実行した場所によらず、いつも同じフォルダに出す
target_compile_definitions(PhotonMap PRIVATE
    UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN
    PM_OUTPUT_DIR="${CMAKE_CURRENT_SOURCE_DIR}/output"
)

if(MSVC)
    target_compile_options(PhotonMap PRIVATE /utf-8 /W4 /permissive-)
endif()

set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT PhotonMap)
