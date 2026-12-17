add_executable(AKAZE
	AKAZESolution.cpp
	${CMAKE_SOURCE_DIR}/glad/gl.h
)

set_target_properties(AKAZE PROPERTIES
	CXX_STANDARD 17
	CXX_STANDARD_REQUIRED ON
)

target_compile_definitions(AKAZE PRIVATE
	GLM_ENABLE_EXPERIMENTAL
	TW_STATIC
	TW_NO_LIB_PRAGMA
	TW_NO_DIRECT3D
	GLEW_STATIC
	_CRT_SECURE_NO_WARNINGS
)

target_link_libraries(AKAZE
    PRIVATE
    OpenGL::GL
    glfw
    ${OpenCV_LIBS}
)
