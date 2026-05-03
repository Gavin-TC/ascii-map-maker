find_package(SDL2 CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(OpenGL REQUIRED)

add_executable (ascii-map-maker
    "ascii-map-maker.cpp"
    "app.cpp"
    "imgui_impl_sdl2.cpp"
    "imgui_impl_opengl3.cpp"
)

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET ascii-map-maker PROPERTY CXX_STANDARD 20)
endif()

target_link_libraries(ascii-map-maker PRIVATE 
    $<TARGET_NAME_IF_EXISTS:SDL2::SDL2main> 
    $<IF:$<TARGET_EXISTS:SDL2::SDL2>,SDL2::SDL2,SDL2::SDL2-static> 
    imgui::imgui
    OpenGL::GL
)

#target_link_options(ascii-map-maker PRIVATE "/ENTRY:mainCRTStartup")