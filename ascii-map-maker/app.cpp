#include "app.h"
#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_opengl3.h"
#include <SDL_opengl.h>
#include <iostream>

App::App(const char* title, int width, int height) {
	_title = title;
	_width = width;
	_height = height;
	_mapData.assign(_mapWidth * _mapHeight, '.');

	// This allows a window to act as a static panel
	_panel_flags |= ImGuiWindowFlags_NoTitleBar;			// Disable window title-bar
	_panel_flags |= ImGuiWindowFlags_NoMove;				// Disable window moving
	_panel_flags |= ImGuiWindowFlags_NoResize;				// Disable resizing
	_panel_flags |= ImGuiWindowFlags_NoCollapse;			// Disable double-click to roll up
	_panel_flags |= ImGuiWindowFlags_NoBringToFrontOnFocus; // Keep it pinned to the background

	LoadConfig();
}

bool App::Initialize() {
	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
		return false;
	}

	const char* glsl_version = "#version 130";
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);

	SDL_WindowFlags flags = (SDL_WindowFlags)(SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
	_window = SDL_CreateWindow(_title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, _width, _height, flags);
	if (_window == nullptr) {
		return false;
	}

	_glContext = SDL_GL_CreateContext(_window);
	SDL_GL_MakeCurrent(_window, _glContext);
	SDL_GL_SetSwapInterval(1); // Enables V-Sync

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO(); (void)io;
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // Allows for keyboard navigation

	ImGui::StyleColorsDark();

	ImGui_ImplSDL2_InitForOpenGL(_window, _glContext);
	ImGui_ImplOpenGL3_Init(glsl_version);

	_isRunning = true;
	return true;
}

void App::Run() {
	ImGuiIO& io = ImGui::GetIO();

	while (_isRunning) {
		HandleInput();

		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplSDL2_NewFrame();
		ImGui::NewFrame();

		RenderUI();

		ImGui::Render();

		glViewport(0, 0, (int)io.DisplaySize.x, (int)io.DisplaySize.y);
		glClearColor(0.15f, 0.15, 0.15f, 1.00f);
		glClear(GL_COLOR_BUFFER_BIT);

		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

		SDL_GL_SwapWindow(_window);
	}

	Shutdown();
}

void App::Shutdown() {
	SaveConfig();

	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplSDL2_Shutdown();
	ImGui::DestroyContext();

	if (_glContext) {
		SDL_GL_DeleteContext(_glContext);
		_glContext = nullptr;
	}

	if (_window) {
		SDL_DestroyWindow(_window);
		_window = nullptr;
	}

	SDL_Quit();
}

void App::HandleInput() {
	SDL_Event event;
	while (SDL_PollEvent(&event)) {
		ImGui_ImplSDL2_ProcessEvent(&event);

		if (event.type == SDL_QUIT) {
			_isRunning = false;
		}

		if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE && event.window.windowID == SDL_GetWindowID(_window))
		{
			_isRunning = false;
		}
	}
}

void App::RenderUI() {
	ImGuiViewport* viewport = ImGui::GetMainViewport();

	DrawTopPanel(viewport);
	DrawLeftPanel(viewport);
	DrawCanvas(viewport);
	DrawRightPanel(viewport);
}

void App::DrawTopPanel(ImGuiViewport* viewport) {
	ImGui::SetNextWindowPos(ImVec2(0, 0));
	ImGui::SetNextWindowSize(ImVec2(viewport->Size.x, 36));

	if (ImGui::BeginMainMenuBar()) {
		if (ImGui::BeginMenu("File")) {
			if (ImGui::MenuItem("New", "Ctrl+N")) {}  // Open a dialog that asks for map width/height
			if (ImGui::MenuItem("Open", "Ctrl+O")) {} // Open a file dialog that 
			if (ImGui::MenuItem("Save"), "Ctrl+S") {}
			ImGui::Separator();
			if (ImGui::MenuItem("Exit", "Alt+F4")) {
				_isRunning = false;
			}

			ImGui::EndMenu();
		}
		if (ImGui::BeginMenu("Edit")) {
			if (ImGui::MenuItem("Undo", "Ctrl+Z")) {}
			if (ImGui::MenuItem("Redo", "Ctrl+Y", false, false)) {}
			ImGui::Separator();
			if (ImGui::MenuItem("Cut", "Ctrl+X")) {}
			if (ImGui::MenuItem("Copy", "Ctrl+C")) {}
			if (ImGui::MenuItem("Paste", "Ctrl+V")) {}

			ImGui::EndMenu();
		}
		if (ImGui::BeginMenu("View")) {
			if (ImGui::MenuItem("Zoom in", "Ctrl+{")) {
				_cameraZoom += 0.1f;
			}
			if (ImGui::MenuItem("Zoom out", "Ctrl+}")) {
				_cameraZoom -= 0.1f;
			}
			ImGui::EndMenu();
		}

		ImGui::EndMenuBar();
	}

	ImGui::End();
}

void App::DrawLeftPanel(ImGuiViewport* viewport) {
	ImGui::SetNextWindowPos(ImVec2(0, _topPanelHeight));
	ImGui::SetNextWindowSize(ImVec2(_leftPanelWidth, viewport->Size.y - _topPanelHeight));

	ImGui::Begin("Left Panel", nullptr, _panel_flags);
	ImGui::Text("Tile Editor");
	ImGui::Separator();
	if (ImGui::Button("Place Tile")) {
		_cursorMode = PLACING;
	}
	ImGui::SameLine();
	if (ImGui::Button("Erase Tile")) {
		_cursorMode = ERASING;
	}
	ImGui::End();
}

void App::DrawRightPanel(ImGuiViewport* viewport) {
	ImGui::SetNextWindowPos(ImVec2(viewport->Size.x - _rightPanelWidth, _topPanelHeight));
	ImGui::SetNextWindowSize(ImVec2(_rightPanelWidth, viewport->Size.y - _topPanelHeight));

	ImGui::Begin("Right Panel", nullptr, _panel_flags);
	ImGui::Text("Inspector");
	ImGui::Separator();
	ImGui::End();
}

void App::DrawCanvas(ImGuiViewport* viewport) {
	ImGui::SetNextWindowPos(ImVec2(_leftPanelWidth, _topPanelHeight));
	ImGui::SetNextWindowSize(ImVec2(viewport->Size.x - (_leftPanelWidth + _rightPanelWidth), viewport->Size.y - _topPanelHeight));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));

	ImGuiIO& io = ImGui::GetIO();
	float panelMaxWidth = io.DisplaySize.x / 2 - 32.0f;

	// Splitters for resizing left/right panels
	ImGuiWindowFlags canvas_flags = _panel_flags | ImGuiWindowFlags_NoScrollbar;
	ImGui::Begin("Canvas", nullptr, _panel_flags);
	ImGui::SetCursorPos(ImVec2(-1, 0));
	ImGui::InvisibleButton("left_splitter", ImVec2(8.0f, ImGui::GetWindowHeight()));
	if (ImGui::IsItemHovered() || ImGui::IsItemActive()) {
		ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
	}
	if (ImGui::IsItemActive()) {
		if (io.MousePos.x > _panelMinWidth && io.MousePos.x < panelMaxWidth) {
			_leftPanelWidth += io.MouseDelta.x;
		}
		if (_leftPanelWidth < _panelMinWidth) _leftPanelWidth = _panelMinWidth;
		if (_leftPanelWidth >  panelMaxWidth) _leftPanelWidth = panelMaxWidth;
	}

	ImGui::SetCursorPos(ImVec2(ImGui::GetWindowWidth() - 8.0f, 0));
	ImGui::InvisibleButton("right_splitter", ImVec2(8.0f, ImGui::GetWindowHeight()));
	if (ImGui::IsItemHovered() || ImGui::IsItemActive()) {
		ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
	}
	if (ImGui::IsItemActive()) {
		float panelMinWidth = viewport->Size.x - _panelMinWidth;
		panelMaxWidth = viewport->Size.x - panelMaxWidth;

		if (io.MousePos.x < panelMinWidth && io.MousePos.x > panelMaxWidth) {
			_rightPanelWidth -= io.MouseDelta.x;
		}
		if (_rightPanelWidth < _panelMinWidth) _rightPanelWidth = _panelMinWidth;
		if (_rightPanelWidth >  panelMaxWidth) _rightPanelWidth = panelMaxWidth;
	}

	ImGui::SetCursorPos(ImVec2(0, 0));
	
	ImVec2 canvas_p0 = ImGui::GetCursorScreenPos();
	ImVec2 canvas_sz = ImGui::GetContentRegionAvail();

	ImGui::InvisibleButton("canvas_bg", canvas_sz);

	static bool is_camera_centered = false;
	static bool is_panning = false;

	if (!is_camera_centered) {
		float total_map_px_w = _mapWidth * _tileSize * _cameraZoom;
		float total_map_px_h = _mapHeight * _tileSize * _cameraZoom;

		_cameraPan.x = (canvas_sz.x - total_map_px_w) * 0.5f;
		_cameraPan.y = (canvas_sz.y - total_map_px_h) * 0.5f;
		is_camera_centered = true;
	}

	if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Middle)) {
		is_panning = true;
	}
	else if (!ImGui::IsMouseDown(ImGuiMouseButton_Middle)) {
		is_panning = false;
	}

	if (is_panning) {
		_cameraPan.x += io.MouseDelta.x;
		_cameraPan.y += io.MouseDelta.y;
		ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
	}

	if (ImGui::IsItemHovered() && io.MouseWheel != 0.0f) {
		float old_zoom = _cameraZoom;

		_cameraZoom += io.MouseWheel * 0.1f;
		if (_cameraZoom < 0.2f) _cameraZoom = 0.2f;
		if (_cameraZoom > 5.0f) _cameraZoom = 5.0f;

		if (_cameraZoom != old_zoom) {
			ImVec2 origin(canvas_p0.x + _cameraPan.x, canvas_p0.y + _cameraPan.y);
			ImVec2 mouse_offset(
				io.MousePos.x - origin.x,
				io.MousePos.y - origin.y
			);

			float zoom_ratio = _cameraZoom / old_zoom;
			ImVec2 new_mouse_offset(
				mouse_offset.x * zoom_ratio,
				mouse_offset.y * zoom_ratio
			);
			_cameraPan.x -= (new_mouse_offset.x - mouse_offset.x);
			_cameraPan.y -= (new_mouse_offset.y - mouse_offset.y);
		}
	}

	DrawMap(viewport);
	DrawGrid(viewport);

	ImGui::End();
	ImGui::PopStyleVar();
}

void App::DrawMap(ImGuiViewport* viewport) {
	ImDrawList* draw_list = ImGui::GetWindowDrawList();

	ImGui::SetCursorPos(ImVec2(0, 0));
	ImVec2 canvas_p0 = ImGui::GetCursorScreenPos();

	ImVec2 origin(canvas_p0.x + _cameraPan.x, canvas_p0.y + _cameraPan.y);
	float zoomed_tile_size = _tileSize * _cameraZoom;

	// Draw a dark grey background matching the exact bounds of the map
	draw_list->AddRectFilled(
		origin,
		ImVec2(origin.x + (_mapWidth * zoomed_tile_size), origin.y + (_mapHeight * zoomed_tile_size)),
		IM_COL32(30, 30, 30, 255)
	);

	ImFont* font = ImGui::GetFont();
	// Set the font size to 80% of the tile size so characters fit safely inside the grid cells
	float font_size = zoomed_tile_size * 0.8f;
	ImU32 text_color = IM_COL32(255, 255, 255, 255);

	for (int y = 0; y < _mapHeight; y++) {
		for (int x = 0; x < _mapWidth; x++) {

			char tile_char = _mapData[GetMapIndex(x, y)];

			// Optional: If you use spaces ' ' for empty tiles, you can skip rendering to save performance
			if (tile_char == ' ') continue;

			// Null-terminate the single character so ImGui can read it as a string
			char text[2] = { tile_char, '\0' };

			// Calculate the absolute position for this specific tile's top-left corner
			ImVec2 tile_pos(origin.x + (x * zoomed_tile_size), origin.y + (y * zoomed_tile_size));

			// Measure the specific character width/height to center it perfectly in the tile
			ImVec2 text_size = font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, text);
			ImVec2 text_pos(
				tile_pos.x + (zoomed_tile_size - text_size.x) * 0.5f,
				tile_pos.y + (zoomed_tile_size - text_size.y) * 0.5f
			);

			// Submit the text to the draw list
			draw_list->AddText(font, font_size, text_pos, text_color, text);
		}
	}
}

void App::DrawGrid(ImGuiViewport* viewport) {
}

void App::LoadConfig() {
	char* prefPath = SDL_GetPrefPath("vpd", "ascii-map-maker");
	if (prefPath == nullptr) {
		return;
	}

	std::string outputPath = std::string(prefPath) + "editor_config.cfg";
	SDL_free(prefPath);

	std::ifstream file(outputPath);
	if (file.is_open()) {
		std::string line;
		while (std::getline(file, line)) {
			std::istringstream iss(line);
			std::string key;

			if (std::getline(iss, key, '=')) {
				if		(key == "LeftPanelWidth")  iss >> _leftPanelWidth;
				else if (key == "RightPanelWidth") iss >> _rightPanelWidth;
			}
		}
	}
}

void App::SaveConfig() {
	char* prefPath = SDL_GetPrefPath("vpd", "ascii-map-maker");
	if (prefPath == nullptr) {
		return;
	}

	std::string outputPath = std::string(prefPath) + "editor_config.cfg";
	SDL_free(prefPath);

	std::ofstream file(outputPath);
	if (file.is_open()) {
		file << "LeftPanelWidth=" << _leftPanelWidth << "\n";
		file << "RightPanelWidth=" << _rightPanelWidth << "\n";
	}
}
