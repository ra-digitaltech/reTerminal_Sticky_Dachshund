idf_component_register(
    SRCS
        "ereader_font.S"
        "book/src/FreeInkBook.cpp"
        "book/src/css/Css.cpp"
        "book/src/epub/ImageProbe.cpp"
        "book/src/epub/PackageParsers.cpp"
        "book/src/epub/XmlSax.cpp"
        "book/src/epub/ZipCatalog.cpp"
        "book/src/layout/ChapterLayout.cpp"
        "book/src/render/ImageRenderer.cpp"
        "book/src/render/PageRenderer.cpp"
        "book/src/text/EntityFilter.cpp"
        "book/src/text/Hyphenator.cpp"
        "book/src/vendor/expat_xmlparse.c"
        "book/src/vendor/expat_xmlrole.c"
        "book/src/vendor/expat_xmltok.c"
        "book/src/vendor/miniz_impl.c"
        "book/src/vendor/pngle_impl.c"
        "book/src/vendor/tjpgd_impl.c"
        "book/src/vendor/unibreak_impl.c"
        "font/src/FontAlloc.c"
        "font/src/Gpos.cpp"
        "font/src/Gsub.cpp"
        "font/src/TtfFont.cpp"
    INCLUDE_DIRS "book/include" "font/include"
    PRIV_INCLUDE_DIRS
        "font/include/freeink_font"
        "font/third_party/stb"
        "book/third_party/expat"
        "book/third_party/libunibreak"
        "book/third_party/pngle"
        "book/third_party/tjpgd"
)

target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)

target_compile_definitions(${COMPONENT_LIB} PRIVATE
    STICKY_EREADER_FONT_FILE="${CMAKE_CURRENT_SOURCE_DIR}/fonts/DejaVuSans.ttf"
)
set_source_files_properties(ereader_font.S PROPERTIES
    OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/fonts/DejaVuSans.ttf"
)
