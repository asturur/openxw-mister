# The DOS sweep knows which pixels are cockpit cutouts, markings and
# visible hulls. Keep that information until the VGA layer is composed.
set(sweep "${xw}/src/xw_dos94/render/sweep_visibility.c")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${sweep}")
file(READ "${sweep}" original)
set(marker "uint8_t material = r->backgroundColor;")
string(REPLACE "${marker}" "${marker}
    dos_hd_span(v->row, v->start, end, v->current, v->current < 128 ? v->mesh[v->current].currentFace : 0);" patched "${original}")
if(patched STREQUAL original)
    message(FATAL_ERROR "DOS visibility pass changed")
endif()
file(CONFIGURE OUTPUT sweep_visibility.c CONTENT
    "void dos_hd_span(unsigned, unsigned, unsigned, unsigned, unsigned);\n${patched}" @ONLY)
set_source_files_properties("${sweep}" PROPERTIES HEADER_FILE_ONLY TRUE)
target_sources(openxw PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/sweep_visibility.c" dos_hd.c)
target_link_options(openxw PRIVATE "-Wl,--wrap=Dos94_Xw_updatescreen"
    "-Wl,--wrap=Dos94_TRACE2_drawface" "-Wl,--wrap=Dos94_XTRANS2_drawxtrans")
set_source_files_properties(dos_hd.c PROPERTIES INCLUDE_DIRECTORIES "${runtime}/include")

# Use OpenXW Modern's 4:3 layout and polygon triangulator directly. Linker
# section GC leaves the desktop buffer upload and shader passes out.
target_sources(openxw PRIVATE
    "${xw}/src/xw_remaster/render_math.c"
    "${xw}/src/xw_remaster/dos_mesh.c"
    "${xw}/src/xw_remaster/dos_triangulate.c")
