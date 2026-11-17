# Visual Studio does not export compile_commands.json. Give clangd the includes
# and definitions from the actual targets, including transitive dependencies.
get_filename_component(loom_msvc_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
get_filename_component(loom_msvc_root "${loom_msvc_bin}/../../.." ABSOLUTE)
get_filename_component(loom_windows_kits_root
    "[HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Windows Kits\\Installed Roots;KitsRoot10]" ABSOLUTE)
set(loom_sdk_include "${loom_windows_kits_root}/Include/${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}")
set(loom_clangd_entries "")
foreach(loom_target IN ITEMS loom_core proto_contract_test)
    get_target_property(loom_sources ${loom_target} SOURCES)
    get_target_property(loom_source_dir ${loom_target} SOURCE_DIR)
    foreach(loom_source IN LISTS loom_sources)
        if(NOT loom_source MATCHES "\\.(cc|cpp|cxx)$")
            continue()
        endif()
        get_filename_component(loom_source "${loom_source}" ABSOLUTE BASE_DIR "${loom_source_dir}")
        string(APPEND loom_clangd_entries
            "{\"directory\":\"${PROJECT_SOURCE_DIR}\",\"file\":\"${loom_source}\",\"arguments\":["
            "\"${CMAKE_CXX_COMPILER}\",\"/nologo\",\"/TP\",\"/std:c++${CMAKE_CXX_STANDARD}\",\"/EHsc\",\"/utf-8\","
            "\"--target=x86_64-pc-windows-msvc\",\"-fms-compatibility-version=${CMAKE_CXX_COMPILER_VERSION}\","
            "\"/imsvc${loom_msvc_root}/include\",\"/imsvc${loom_sdk_include}/ucrt\",\"/imsvc${loom_sdk_include}/um\","
            "\"/imsvc${loom_sdk_include}/shared\",\"/imsvc${loom_sdk_include}/winrt\",\"/imsvc${loom_sdk_include}/cppwinrt\","
            "\"$<IF:$<CONFIG:Debug>,/MDd,/MD>\",\"/DWIN32\",\"/D_WINDOWS\","
            "\"/D$<JOIN:$<TARGET_PROPERTY:${loom_target},COMPILE_DEFINITIONS>,\",\"/D>\","
            "\"/I$<JOIN:$<TARGET_PROPERTY:${loom_target},INCLUDE_DIRECTORIES>,\",\"/I>\","
            "\"/c\",\"${loom_source}\"]},\n")
    endforeach()
endforeach()
string(REGEX REPLACE ",\n$" "\n" loom_clangd_entries "${loom_clangd_entries}")
file(GENERATE
    OUTPUT "${PROJECT_BINARY_DIR}/clangd/$<CONFIG>/compile_commands.json"
    CONTENT "[\n${loom_clangd_entries}]\n"
)
