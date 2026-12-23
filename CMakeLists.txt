cmake_minimum_required(VERSION 3.20)

project(poochydex_vita LANGUAGES C CXX ASM)
include("${VITASDK}/share/vita.cmake" REQUIRED)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release)
endif()

set(VITA_APP_NAME "Poochydex Vita")
# It identifies the app on the console: with another one, an update would be another app.
set(VITA_TITLEID "PDEX00001")
# Version 0.1.0: the console only has room for two numbers.
set(VITA_VERSION "00.10")

add_executable(${PROJECT_NAME})

set_target_properties(${PROJECT_NAME} PROPERTIES
	CXX_STANDARD 17
	CXX_STANDARD_REQUIRED ON
)

target_compile_options(${PROJECT_NAME} PRIVATE
	-Wall
	$<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions -fno-rtti>
)

# The Jansson of VitaSDK is position-independent code, and vita-elf-create rejects it with "Invalid
# relocation type 25". This is the same version, built without it.
include(FetchContent)
set(JANSSON_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(JANSSON_EXAMPLES OFF CACHE BOOL "" FORCE)
set(JANSSON_WITHOUT_TESTS ON CACHE BOOL "" FORCE)
set(JANSSON_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(jansson
	URL https://github.com/akheron/jansson/releases/download/v2.15.1/jansson-2.15.1.tar.gz
	URL_HASH SHA256=0c7114dc0b2d22a670724a1f95922029d7077c19dbf79a584cb8084d2f267f2f
	DOWNLOAD_EXTRACT_TIMESTAMP OFF
)
FetchContent_MakeAvailable(jansson)
set_target_properties(jansson PROPERTIES POSITION_INDEPENDENT_CODE OFF)
target_compile_options(jansson PRIVATE -w)

find_package(PkgConfig REQUIRED)
pkg_check_modules(CURL      REQUIRED IMPORTED_TARGET libcurl)
pkg_check_modules(SDL2      REQUIRED IMPORTED_TARGET sdl2)
pkg_check_modules(SDL2IMAGE REQUIRED IMPORTED_TARGET SDL2_image)
pkg_check_modules(SDL2TTF   REQUIRED IMPORTED_TARGET SDL2_ttf)
# SDL2_ttf.pc does not declare HarfBuzz, SDL2_image.pc does not declare libpng and libjpeg, but the
# libraries were built with them.
pkg_check_modules(HARFBUZZ  REQUIRED IMPORTED_TARGET harfbuzz)
pkg_check_modules(FREETYPE  REQUIRED IMPORTED_TARGET freetype2)
pkg_check_modules(PNG       REQUIRED IMPORTED_TARGET libpng)
pkg_check_modules(JPEG      REQUIRED IMPORTED_TARGET libjpeg)

# The compiler already links the whole libpthread because of the -pthread of OpenSSL. The one that
# libwebp asks for would define everything twice.
get_target_property(SDL2IMAGE_LIBRARIES PkgConfig::SDL2IMAGE INTERFACE_LINK_LIBRARIES)
list(FILTER SDL2IMAGE_LIBRARIES EXCLUDE REGEX "pthread")
set_target_properties(PkgConfig::SDL2IMAGE PROPERTIES
	INTERFACE_LINK_LIBRARIES "${SDL2IMAGE_LIBRARIES}"
)

# The startup files of VitaSDK lack a mark that the linker wants, and the console does not use it.
target_link_options(${PROJECT_NAME} PRIVATE -Wl,--no-warn-execstack)

# source/platform/openssl_locks.cpp has the functions that take their place.
foreach(LOCK_FUNCTION lock_new lock_free read_lock write_lock unlock)
	target_link_options(${PROJECT_NAME} PRIVATE -Wl,--wrap=CRYPTO_THREAD_${LOCK_FUNCTION})
endforeach()

target_link_libraries(${PROJECT_NAME} PRIVATE
	PkgConfig::SDL2IMAGE
	PkgConfig::PNG
	PkgConfig::JPEG
	PkgConfig::SDL2TTF
	PkgConfig::HARFBUZZ
	PkgConfig::FREETYPE
	PkgConfig::SDL2
	PkgConfig::CURL
	jansson
	SceNet_stub
	SceNetCtl_stub
	SceRtc_stub
	SceSysmodule_stub
	SceCtrl_stub
	SceTouch_stub
)

target_include_directories(${PROJECT_NAME} PRIVATE source)
target_include_directories(${PROJECT_NAME} SYSTEM PRIVATE third_party)

target_sources(${PROJECT_NAME} PRIVATE
	data/cacert.S
	data/music.S
	third_party/decoders.c
	source/main.cpp
	source/api/cry_loader.cpp
	source/api/detail_loader.cpp
	source/api/evolution_loader.cpp
	source/api/fetch.cpp
	source/api/json.cpp
	source/api/known_forms.cpp
	source/api/pokeapi.cpp
	source/api/pokemon_catalog.cpp
	source/api/pokemon_detail.cpp
	source/api/poochydex_api.cpp
	source/audio/built_in_song.cpp
	source/audio/music_stream.cpp
	source/audio/song.cpp
	source/audio/sound_decoder.cpp
	source/audio/speaker.cpp
	source/cache/sd_cache.cpp
	source/gfx/renderer.cpp
	source/gfx/shapes.cpp
	source/gfx/texture_loader.cpp
	source/input/gamepad.cpp
	source/input/touch_screen.cpp
	source/localization/names.cpp
	source/net/certificates.cpp
	source/net/host_addresses.cpp
	source/net/http.cpp
	source/net/network.cpp
	source/platform/inet_pton.cpp
	source/platform/memory.cpp
	source/platform/openssl_locks.cpp
	source/platform/worker_thread.cpp
	source/ui/app.cpp
	source/ui/cry_button.cpp
	source/ui/cry_player.cpp
	source/ui/detail_card.cpp
	source/ui/detail_screen.cpp
	source/ui/detail_view.cpp
	source/ui/evolution_label.cpp
	source/ui/evolution_panel.cpp
	source/ui/failure_message.cpp
	source/ui/filter_panel.cpp
	source/ui/forms_panel.cpp
	source/ui/games_panel.cpp
	source/ui/list_screen.cpp
	source/ui/loading_spinner.cpp
	source/ui/pokeball_card.cpp
	source/ui/pokedex_entries.cpp
	source/ui/pokemon_card.cpp
	source/ui/pokemon_filter.cpp
	source/ui/pokemon_labels.cpp
	source/ui/pokemon_pictures.cpp
	source/ui/pokemon_selection.cpp
	source/ui/row_scroll.cpp
	source/ui/screen_bars.cpp
	source/ui/settings.cpp
	source/ui/stats_table.cpp
	source/ui/touch_buttons.cpp
	source/ui/type_badges.cpp
)

# The warnings of the audio decoders are not ours to fix.
set_source_files_properties(third_party/decoders.c PROPERTIES COMPILE_OPTIONS -w)

# The certificates and the song are included by the assembler, which does not tell CMake about them.
set_source_files_properties(data/cacert.S data/music.S PROPERTIES
	INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/data"
)
set_source_files_properties(data/cacert.S PROPERTIES
	OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/data/cacert.pem"
)
set_source_files_properties(data/music.S PROPERTIES
	OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/data/music.ogg"
)

vita_create_self(${PROJECT_NAME}.self ${PROJECT_NAME})
vita_create_vpk(${PROJECT_NAME}.vpk ${VITA_TITLEID} ${PROJECT_NAME}.self
	VERSION ${VITA_VERSION}
	NAME ${VITA_APP_NAME}
	FILE assets/sce_sys/icon0.png sce_sys/icon0.png
	FILE assets/sce_sys/pic0.png sce_sys/pic0.png
	FILE assets/sce_sys/livearea/contents/bg.png sce_sys/livearea/contents/bg.png
	FILE assets/sce_sys/livearea/contents/startup.png sce_sys/livearea/contents/startup.png
	FILE assets/sce_sys/livearea/contents/template.xml sce_sys/livearea/contents/template.xml
	FILE data/fonts/MPLUS1p-Medium.ttf font.ttf
	FILE THIRD_PARTY_LICENSES.txt licenses.txt
)
