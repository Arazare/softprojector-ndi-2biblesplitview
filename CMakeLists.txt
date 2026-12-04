cmake_minimum_required(VERSION 3.21)

if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin" AND NOT DEFINED CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "Build universal macOS binaries")
endif()

if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin" AND NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "13.0" CACHE STRING "Minimum macOS deployment target")
endif()

project(SoftProjector VERSION 2.0 LANGUAGES CXX)

if(APPLE)
    enable_language(OBJCXX)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOUIC_SEARCH_PATHS "${CMAKE_CURRENT_SOURCE_DIR}/src/ui")

set_source_files_properties(src/icons/softprojector.icns PROPERTIES
    MACOSX_PACKAGE_LOCATION Resources
)

find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Network
    Sql
    Qml
    Quick
    PrintSupport
    Multimedia
    MultimediaWidgets
)

qt_add_executable(SoftProjector
    MANUAL_FINALIZATION
    MACOSX_BUNDLE
    WIN32
    src/sources/main.cpp
    src/sources/softprojector.cpp
    src/sources/songwidget.cpp
    src/sources/biblewidget.cpp
    src/sources/editwidget.cpp
    src/sources/song.cpp
    src/sources/bible.cpp
    src/sources/settingsdialog.cpp
    src/sources/aboutdialog.cpp
    src/sources/addsongbookdialog.cpp
    src/sources/highlight.cpp
    src/sources/managedatadialog.cpp
    src/sources/managedata.cpp
    src/sources/announcewidget.cpp
    src/sources/helpdialog.cpp
    src/sources/songcounter.cpp
    src/sources/bibleinformationdialog.cpp
    src/sources/settings.cpp
    src/sources/generalsettingwidget.cpp
    src/sources/biblesettingwidget.cpp
    src/sources/songsettingwidget.cpp
    src/sources/announcementsettingwidget.cpp
    src/sources/printpreviewdialog.cpp
    src/sources/controlbutton.cpp
    src/sources/passivesettingwidget.cpp
    src/sources/theme.cpp
    src/sources/picturewidget.cpp
    src/sources/slideshow.cpp
    src/sources/mediawidget.cpp
    src/sources/videoplayerwidget.cpp
    src/sources/videoinfo.cpp
    src/sources/spfunctions.cpp
    src/sources/slideshoweditor.cpp
    src/sources/editannouncementdialog.cpp
    src/sources/announcement.cpp
    src/sources/schedule.cpp
    src/sources/picturesettingwidget.cpp
    src/sources/aidetectionsettingwidget.cpp
    src/sources/moduledownloaddialog.cpp
    src/sources/moduleprogressdialog.cpp
    src/sources/displaysetting.cpp
    src/sources/projectordisplayscreen.cpp
    src/sources/imagegenerator.cpp
    src/sources/spimageprovider.cpp
    src/sources/mediacontrol.cpp
    src/sources/ndislidesender.cpp
    src/sources/startuplogger.cpp
    src/sources/biblekeymap.cpp
    src/sources/rhemareceiver.cpp
    src/sources/aidetectionwidget.cpp
    src/headers/softprojector.hpp
    src/headers/songwidget.hpp
    src/headers/biblewidget.hpp
    src/headers/biblekeymap.hpp
    src/headers/rhemareceiver.hpp
    src/headers/aidetectionwidget.hpp
    src/headers/editwidget.hpp
    src/headers/song.hpp
    src/headers/bible.hpp
    src/headers/settingsdialog.hpp
    src/headers/aboutdialog.hpp
    src/headers/addsongbookdialog.hpp
    src/headers/highlight.hpp
    src/headers/managedatadialog.hpp
    src/headers/managedata.hpp
    src/headers/announcewidget.hpp
    src/headers/helpdialog.hpp
    src/headers/songcounter.hpp
    src/headers/bibleinformationdialog.hpp
    src/headers/settings.hpp
    src/headers/generalsettingwidget.hpp
    src/headers/biblesettingwidget.hpp
    src/headers/songsettingwidget.hpp
    src/headers/announcementsettingwidget.hpp
    src/headers/printpreviewdialog.hpp
    src/headers/controlbutton.hpp
    src/headers/passivesettingwidget.hpp
    src/headers/theme.hpp
    src/headers/picturewidget.hpp
    src/headers/slideshow.hpp
    src/headers/mediawidget.hpp
    src/headers/videoplayerwidget.hpp
    src/headers/videoinfo.hpp
    src/headers/spfunctions.hpp
    src/headers/slideshoweditor.hpp
    src/headers/editannouncementdialog.hpp
    src/headers/announcement.hpp
    src/headers/schedule.hpp
    src/headers/picturesettingwidget.hpp
    src/headers/aidetectionsettingwidget.hpp
    src/headers/moduledownloaddialog.hpp
    src/headers/moduleprogressdialog.hpp
    src/headers/displaysetting.hpp
    src/headers/projectordisplayscreen.hpp
    src/headers/imagegenerator.hpp
    src/headers/spimageprovider.hpp
    src/headers/mediacontrol.hpp
    src/headers/ndislidesender.hpp
    src/headers/startuplogger.hpp
    src/ui/softprojector.ui
    src/ui/songwidget.ui
    src/ui/biblewidget.ui
    src/ui/editwidget.ui
    src/ui/settingsdialog.ui
    src/ui/aboutdialog.ui
    src/ui/addsongbookdialog.ui
    src/ui/managedatadialog.ui
    src/ui/announcewidget.ui
    src/ui/helpdialog.ui
    src/ui/songcounter.ui
    src/ui/bibleinformationdialog.ui
    src/ui/generalsettingwidget.ui
    src/ui/biblesettingwidget.ui
    src/ui/songsettingwidget.ui
    src/ui/announcementsettingwidget.ui
    src/ui/printpreviewdialog.ui
    src/ui/passivesettingwidget.ui
    src/ui/picturewidget.ui
    src/ui/mediawidget.ui
    src/ui/slideshoweditor.ui
    src/ui/editannouncementdialog.ui
    src/ui/picturesettingwidget.ui
    src/ui/moduledownloaddialog.ui
    src/ui/moduleprogressdialog.ui
    src/ui/projectordisplayscreen.ui
    src/ui/mediacontrol.ui
    src/softprojector.qrc
    src/icons/softprojector.icns
)

if(APPLE)
    file(GLOB SOFTPROJECTOR_TRANSLATION_FILES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/translations/softpro_*.qm"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/translations/flag_*.png"
    )
    set(SOFTPROJECTOR_COPY_TRANSLATION_COMMANDS)
    foreach(translation_file IN LISTS SOFTPROJECTOR_TRANSLATION_FILES)
        list(APPEND SOFTPROJECTOR_COPY_TRANSLATION_COMMANDS
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${translation_file}" "$<TARGET_BUNDLE_DIR:SoftProjector>/Contents/Resources/translations"
        )
    endforeach()

    add_custom_command(TARGET SoftProjector POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_BUNDLE_DIR:SoftProjector>/Contents/Resources/translations"
        ${SOFTPROJECTOR_COPY_TRANSLATION_COMMANDS}
        VERBATIM
    )
endif()

if(WIN32)
    target_sources(SoftProjector PRIVATE src/softprojector.rc)
endif()

if(APPLE)
    target_sources(SoftProjector PRIVATE
        src/sources/macwindowutils.mm
        src/headers/macwindowutils.hpp
    )
    target_link_libraries(SoftProjector PRIVATE "-framework AppKit")
endif()

target_include_directories(SoftProjector PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_BINARY_DIR}"
)

target_link_libraries(SoftProjector PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
    Qt6::Sql
    Qt6::Qml
    Qt6::Quick
    Qt6::PrintSupport
    Qt6::Multimedia
    Qt6::MultimediaWidgets
)

if(APPLE)
    # Qt 6.11's qyieldcpu.h can select __yield() with newer Xcode/Clang
    # without declaring it for the arm64 slice.
    target_compile_definitions(SoftProjector PRIVATE __yield=__builtin_arm_yield)
endif()

if(APPLE)
    set(NDI_SDK_DEFAULT_ROOT "/Library/NDI SDK for Apple")
elseif(MSVC)
    set(NDI_SDK_DEFAULT_ROOT "C:/Program Files/NDI/NDI 6 SDK")
endif()

if(DEFINED NDI_SDK_DEFAULT_ROOT)
    if(DEFINED ENV{NDI_SDK_ROOT})
        set(NDI_SDK_ROOT "$ENV{NDI_SDK_ROOT}" CACHE PATH "NDI SDK installation directory")
    else()
        set(NDI_SDK_ROOT "${NDI_SDK_DEFAULT_ROOT}" CACHE PATH "NDI SDK installation directory")
    endif()

    find_path(NDI_INCLUDE_DIR
        NAMES Processing.NDI.Lib.h
        HINTS "${NDI_SDK_ROOT}/include" "${NDI_SDK_ROOT}/Include"
        NO_DEFAULT_PATH
    )

    if(APPLE)
        find_library(NDI_LIBRARY
            NAMES ndi libndi
            HINTS "${NDI_SDK_ROOT}/lib/macOS"
            NO_DEFAULT_PATH
        )
    elseif(MSVC)
        find_library(NDI_LIBRARY
            NAMES Processing.NDI.Lib.x64
            HINTS "${NDI_SDK_ROOT}/Lib/x64"
            NO_DEFAULT_PATH
        )
    endif()

    if(NDI_INCLUDE_DIR)
        message(STATUS "Enabling NDI slide output support from ${NDI_SDK_ROOT}")
        target_compile_definitions(SoftProjector PRIVATE HAS_NDI_SDK)
        target_include_directories(SoftProjector PRIVATE "${NDI_INCLUDE_DIR}")
        # The NDI runtime is loaded dynamically (QLibrary) so the app starts without it;
        # do NOT link the NDI import library here.

        if(APPLE AND NDI_LIBRARY)
            set_property(TARGET SoftProjector APPEND PROPERTY BUILD_RPATH "@executable_path/../Frameworks")
            set_property(TARGET SoftProjector APPEND PROPERTY INSTALL_RPATH "@executable_path/../Frameworks")
            add_custom_command(TARGET SoftProjector POST_BUILD
                COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_BUNDLE_DIR:SoftProjector>/Contents/Frameworks"
                COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${NDI_LIBRARY}" "$<TARGET_BUNDLE_DIR:SoftProjector>/Contents/Frameworks/libndi.dylib"
                VERBATIM
            )
        endif()
    else()
        message(STATUS "NDI SDK not found at ${NDI_SDK_ROOT}. Building without NDI slide output support.")
    endif()
endif()

set_target_properties(SoftProjector PROPERTIES
    MACOSX_BUNDLE_GUI_IDENTIFIER "org.softprojector.SoftProjector"
    MACOSX_BUNDLE_BUNDLE_NAME "SoftProjector"
    MACOSX_BUNDLE_EXECUTABLE_NAME "SoftProjector"
    MACOSX_BUNDLE_ICON_FILE "softprojector.icns"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
)

if(APPLE)
    # Custom Info.plist: adds NSHighResolutionCapable and the local-network /
    # Bonjour keys that NDI discovery needs on macOS 15+.
    set_target_properties(SoftProjector PROPERTIES
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/src/macos/Info.plist.in"
    )
endif()

qt_finalize_executable(SoftProjector)
