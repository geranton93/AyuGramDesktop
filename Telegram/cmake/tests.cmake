# This file is part of Telegram Desktop,
# the official desktop application for the Telegram messaging service.
#
# For license and copyright information please follow this link:
# https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL

add_executable(test_stories_content)
init_target(test_stories_content "(tests)")

target_include_directories(test_stories_content PRIVATE ${src_loc})
nice_target_sources(test_stories_content ${src_loc}
PRIVATE
    tests/test_stories_content.cpp
)

target_link_libraries(test_stories_content
PRIVATE
    desktop-app::lib_base
    desktop-app::external_qt
)

add_dependencies(Telegram test_stories_content)

add_executable(test_text WIN32)
init_target(test_text "(tests)")

target_include_directories(test_text PRIVATE ${src_loc})

nice_target_sources(test_text ${src_loc}
PRIVATE
    tests/test_main.cpp
    tests/test_main.h
    tests/test_text.cpp
)

nice_target_sources(test_text ${res_loc}
PRIVATE
    qrc/emoji_1.qrc
    qrc/emoji_2.qrc
    qrc/emoji_3.qrc
    qrc/emoji_4.qrc
    qrc/emoji_5.qrc
    qrc/emoji_6.qrc
    qrc/emoji_7.qrc
    qrc/emoji_8.qrc
)

target_link_libraries(test_text
PRIVATE
    desktop-app::lib_base
    desktop-app::lib_crl
    desktop-app::lib_ui
    desktop-app::external_qt
    desktop-app::external_qt_static_plugins
)

set_target_properties(test_text PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

add_dependencies(Telegram test_text)

target_prepare_qrc(test_text)

if (APPLE)
    add_custom_command(TARGET test_text POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:test_text>/Contents/Resources"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_BINARY_DIR}/test_text.rcc"
            "${CMAKE_BINARY_DIR}/lib_ui.rcc"
            "$<TARGET_FILE_DIR:test_text>/Contents/Resources/"
    )
endif()

add_executable(test_data_unsent_read_generation)
init_target(test_data_unsent_read_generation "(tests)")

target_include_directories(test_data_unsent_read_generation PRIVATE ${src_loc})

nice_target_sources(test_data_unsent_read_generation ${src_loc}
PRIVATE
    tests/data_unsent_read_generation_test.cpp
)

set_target_properties(test_data_unsent_read_generation PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)

add_dependencies(Telegram test_data_unsent_read_generation)

add_executable(test_data_unsent_read_till)
init_target(test_data_unsent_read_till "(tests)")

target_include_directories(test_data_unsent_read_till PRIVATE ${src_loc})

nice_target_sources(test_data_unsent_read_till ${src_loc}
PRIVATE
    tests/data_unsent_read_till_test.cpp
)

set_target_properties(test_data_unsent_read_till PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)

add_dependencies(Telegram test_data_unsent_read_till)

add_executable(test_ayu_ghost_mode_peer_exceptions)
init_target(test_ayu_ghost_mode_peer_exceptions "(tests)")

target_include_directories(test_ayu_ghost_mode_peer_exceptions PRIVATE ${src_loc})

nice_target_sources(test_ayu_ghost_mode_peer_exceptions ${src_loc}
PRIVATE
    tests/ayu_ghost_mode_peer_exceptions_test.cpp
)

set_target_properties(test_ayu_ghost_mode_peer_exceptions PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)

add_dependencies(Telegram test_ayu_ghost_mode_peer_exceptions)

add_executable(test_filter_cache)
init_target(test_filter_cache "(tests)")
target_include_directories(test_filter_cache PRIVATE ${src_loc})
nice_target_sources(test_filter_cache ${src_loc}
PRIVATE
    tests/filter_cache_test.cpp
)
target_link_libraries(test_filter_cache PRIVATE
    desktop-app::lib_base
    desktop-app::external_qt
)
set_target_properties(test_filter_cache PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)
add_dependencies(Telegram test_filter_cache)

add_executable(test_filter_regex)
init_target(test_filter_regex "(tests)")
target_include_directories(test_filter_regex PRIVATE ${src_loc})
nice_target_sources(test_filter_regex ${src_loc}
PRIVATE
    tests/filter_regex_test.cpp
)
target_link_libraries(test_filter_regex PRIVATE ayugram::lib_icu)
set_target_properties(test_filter_regex PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)
add_dependencies(Telegram test_filter_regex)

add_executable(test_ayu_archive_schema)
init_target(test_ayu_archive_schema "(tests)")

target_include_directories(test_ayu_archive_schema PRIVATE ${src_loc})

nice_target_sources(test_ayu_archive_schema ${src_loc}
PRIVATE
    ayu/libs/sqlite/sqlite3.c
    ayu/libs/sqlite/sqlite3.h
    ayu/libs/sqlite/sqlite_orm.h
    tests/ayu_archive_schema_test.cpp
)

set_target_properties(test_ayu_archive_schema PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)

add_dependencies(Telegram test_ayu_archive_schema)

add_executable(test_bot_menu_hold WIN32)
init_target(test_bot_menu_hold "(tests)")

target_include_directories(test_bot_menu_hold PRIVATE ${src_loc})

nice_target_sources(test_bot_menu_hold ${src_loc}
PRIVATE
    history/view/controls/history_view_bot_menu_hold.cpp
    tests/test_main.cpp
    tests/test_main.h
    tests/test_bot_menu_hold.cpp
)

nice_target_sources(test_bot_menu_hold ${res_loc}
PRIVATE
    qrc/emoji_1.qrc
    qrc/emoji_2.qrc
    qrc/emoji_3.qrc
    qrc/emoji_4.qrc
    qrc/emoji_5.qrc
    qrc/emoji_6.qrc
    qrc/emoji_7.qrc
    qrc/emoji_8.qrc
)

target_link_libraries(test_bot_menu_hold
PRIVATE
    desktop-app::lib_base
    desktop-app::lib_crl
    desktop-app::lib_ui
    desktop-app::external_qt
    desktop-app::external_qt_static_plugins
)

set_target_properties(test_bot_menu_hold PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

add_dependencies(Telegram test_bot_menu_hold)

target_prepare_qrc(test_bot_menu_hold)

if (APPLE)
    add_custom_command(TARGET test_bot_menu_hold POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:test_bot_menu_hold>/Contents/Resources"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_BINARY_DIR}/test_bot_menu_hold.rcc"
            "${CMAKE_BINARY_DIR}/lib_ui.rcc"
            "$<TARGET_FILE_DIR:test_bot_menu_hold>/Contents/Resources/"
    )
endif()

add_executable(test_translate_tagged_html)
init_target(test_translate_tagged_html "(tests)")
target_include_directories(test_translate_tagged_html PRIVATE ${src_loc})
nice_target_sources(test_translate_tagged_html ${src_loc}
PRIVATE
    ayu/features/translator/tagged_html.cpp
    tests/translate_tagged_html_test.cpp
)
target_link_libraries(test_translate_tagged_html PRIVATE desktop-app::external_qt)
set_target_properties(test_translate_tagged_html PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)
add_dependencies(Telegram test_translate_tagged_html)
