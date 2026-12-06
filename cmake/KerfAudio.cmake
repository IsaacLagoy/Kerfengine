# Ogg Vorbis encoding for game audio
# Builds the kerf_oggenc tool and defines kerf_convert_audio
# libogg and libvorbis are compiled here because their own CMake files look for a system Ogg install

include_guard(GLOBAL)

set(KERF_AUDIO_TOOLS_DIR "${CMAKE_CURRENT_LIST_DIR}/../tools/oggenc")

# fills in the header that the libogg build system normally generates
function(kerf_configure_ogg_types source_dir binary_dir)
    set(INCLUDE_INTTYPES_H 1)
    set(INCLUDE_STDINT_H 1)
    set(INCLUDE_SYS_TYPES_H 1)
    set(SIZE16 int16_t)
    set(USIZE16 uint16_t)
    set(SIZE32 int32_t)
    set(USIZE32 uint32_t)
    set(SIZE64 int64_t)
    set(USIZE64 uint64_t)
    configure_file(
        "${source_dir}/include/ogg/config_types.h.in"
        "${binary_dir}/include/ogg/config_types.h"
        @ONLY
    )
endfunction()

if(KERF_BUILD_AUDIO_TOOLS)
    include(FetchContent)

    message(STATUS "Fetching libogg 1.3.6")
    FetchContent_Populate(kerf_ogg QUIET
        GIT_REPOSITORY https://github.com/xiph/ogg.git
        GIT_TAG v1.3.6
        GIT_SHALLOW TRUE
        SOURCE_DIR "${CMAKE_BINARY_DIR}/_deps/kerf_ogg-src"
        BINARY_DIR "${CMAKE_BINARY_DIR}/_deps/kerf_ogg-build"
        SUBBUILD_DIR "${CMAKE_BINARY_DIR}/_deps/kerf_ogg-subbuild"
    )

    message(STATUS "Fetching libvorbis 1.3.7")
    FetchContent_Populate(kerf_vorbis QUIET
        GIT_REPOSITORY https://github.com/xiph/vorbis.git
        GIT_TAG v1.3.7
        GIT_SHALLOW TRUE
        SOURCE_DIR "${CMAKE_BINARY_DIR}/_deps/kerf_vorbis-src"
        BINARY_DIR "${CMAKE_BINARY_DIR}/_deps/kerf_vorbis-build"
        SUBBUILD_DIR "${CMAKE_BINARY_DIR}/_deps/kerf_vorbis-subbuild"
    )

    kerf_configure_ogg_types("${kerf_ogg_SOURCE_DIR}" "${kerf_ogg_BINARY_DIR}")

    add_library(kerf_ogg STATIC EXCLUDE_FROM_ALL
        "${kerf_ogg_SOURCE_DIR}/src/bitwise.c"
        "${kerf_ogg_SOURCE_DIR}/src/framing.c"
    )
    target_include_directories(kerf_ogg SYSTEM PUBLIC
        "${kerf_ogg_SOURCE_DIR}/include"
        "${kerf_ogg_BINARY_DIR}/include"
    )

    # the encoder half of libvorbis, matching its lib/CMakeLists.txt minus vorbisfile
    set(KERF_VORBIS_SOURCES
        mdct.c smallft.c block.c envelope.c window.c lsp.c lpc.c analysis.c synthesis.c psy.c
        info.c floor1.c floor0.c res0.c mapping0.c registry.c codebook.c sharedbook.c lookup.c
        bitrate.c vorbisenc.c
    )
    list(TRANSFORM KERF_VORBIS_SOURCES PREPEND "${kerf_vorbis_SOURCE_DIR}/lib/")

    add_library(kerf_vorbis STATIC EXCLUDE_FROM_ALL ${KERF_VORBIS_SOURCES})
    target_include_directories(kerf_vorbis
        SYSTEM PUBLIC "${kerf_vorbis_SOURCE_DIR}/include"
        PRIVATE "${kerf_vorbis_SOURCE_DIR}/lib"
    )
    target_link_libraries(kerf_vorbis PUBLIC kerf_ogg)
    if(UNIX AND NOT APPLE)
        target_link_libraries(kerf_vorbis PRIVATE m)
    endif()
    if(MSVC)
        target_compile_definitions(kerf_vorbis PRIVATE
            _CRT_SECURE_NO_WARNINGS
            _CRT_SECURE_NO_DEPRECATE
            _CRT_NONSTDC_NO_DEPRECATE
        )
    endif()

    add_executable(kerf_oggenc EXCLUDE_FROM_ALL "${KERF_AUDIO_TOOLS_DIR}/kerf_oggenc.cpp")
    target_compile_features(kerf_oggenc PRIVATE cxx_std_17)
    target_link_libraries(kerf_oggenc PRIVATE kerf_vorbis kerf_miniaudio)
    kerf_apply_warning_flags(kerf_oggenc)
    kerf_apply_sanitizer_flags(kerf_oggenc PRIVATE)
endif()

# kerf_convert_audio TARGET <target> SOURCE_DIR <dir> OUTPUT_DIR <dir> [QUALITY <0 to 10>]
# Every .wav under SOURCE_DIR becomes an .ogg at the same relative path under OUTPUT_DIR
# Relative paths resolve against the calling directory, QUALITY defaults to 6
# Encoding runs before TARGET builds and only redoes files whose WAV changed
function(kerf_convert_audio)
    cmake_parse_arguments(PARSE_ARGV 0 ARG "" "TARGET;SOURCE_DIR;OUTPUT_DIR;QUALITY" "")
    if(ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "kerf_convert_audio got unknown arguments ${ARG_UNPARSED_ARGUMENTS}")
    endif()
    foreach(required IN ITEMS TARGET SOURCE_DIR OUTPUT_DIR)
        if(NOT ARG_${required})
            message(FATAL_ERROR "kerf_convert_audio needs ${required}")
        endif()
    endforeach()
    if(NOT TARGET ${ARG_TARGET})
        message(FATAL_ERROR "kerf_convert_audio target ${ARG_TARGET} does not exist yet")
    endif()
    if(NOT TARGET kerf_oggenc)
        message(FATAL_ERROR "kerf_convert_audio needs KERF_BUILD_AUDIO_TOOLS set to ON")
    endif()
    if(NOT DEFINED ARG_QUALITY)
        set(ARG_QUALITY 6)
    endif()

    get_filename_component(source_dir "${ARG_SOURCE_DIR}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    get_filename_component(output_dir "${ARG_OUTPUT_DIR}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_BINARY_DIR}")

    file(GLOB_RECURSE wav_files CONFIGURE_DEPENDS "${source_dir}/*.wav")
    if(NOT wav_files)
        message(WARNING "kerf_convert_audio found no .wav files in ${source_dir}")
    endif()

    set(ogg_files)
    foreach(wav IN LISTS wav_files)
        file(RELATIVE_PATH relative "${source_dir}" "${wav}")
        string(REGEX REPLACE "\\.wav$" ".ogg" relative "${relative}")
        set(ogg "${output_dir}/${relative}")
        add_custom_command(
            OUTPUT "${ogg}"
            COMMAND kerf_oggenc "${wav}" "${ogg}" ${ARG_QUALITY}
            DEPENDS "${wav}" kerf_oggenc
            COMMENT "Encoding ${relative}"
            VERBATIM
        )
        list(APPEND ogg_files "${ogg}")
    endforeach()

    add_custom_target(${ARG_TARGET}_audio ALL DEPENDS ${ogg_files})
    add_dependencies(${ARG_TARGET} ${ARG_TARGET}_audio)
endfunction()
