cmake_minimum_required(VERSION 3.15)
project(SemiDataPersistence CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.11.3
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(nlohmann_json)

add_executable(semi_dp
    src/DataPersistence.cpp
    src/main.cpp
)
target_include_directories(semi_dp PRIVATE src)
target_link_libraries(semi_dp PRIVATE nlohmann_json::nlohmann_json)

# 빌드 후 data/ 폴더를 실행 파일 옆에 복사
add_custom_command(TARGET semi_dp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${PROJECT_SOURCE_DIR}/data"
        "$<TARGET_FILE_DIR:semi_dp>/data"
    COMMENT "data/ 복사 -> 빌드 출력 디렉토리"
)
