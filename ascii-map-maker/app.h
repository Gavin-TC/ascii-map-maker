#pragma once
#include <SDL.h>
#include "imgui_impl_opengl3.h"
#include <vector>
#include <fstream>
#include <string>
#include <sstream>

class App {
public:
	enum CursorMode {
		PLACING,
		ERASING,
		CURSOR_MODE_COUNT
	};

	App(const char* title, int width, int height);

	bool Initialize();
	void Run();
	void Shutdown();

private:
	void LoadConfig();
	void SaveConfig();

	void HandleInput();
	void RenderUI();

	void DrawTopPanel(ImGuiViewport* viewport);
	void DrawLeftPanel(ImGuiViewport* viewport);
	void DrawRightPanel(ImGuiViewport* viewport);
	void DrawCanvas(ImGuiViewport* viewport);

	void DrawMap(ImGuiViewport* viewport);
	void DrawGrid(ImGuiViewport* viewport);

	int GetMapIndex(int x, int y) { // Helper function to access 1D array like 2D
		return (y * _mapWidth) + x;
	}

	const char* _title;
	int _width, _height;
	bool _isRunning = false;

	ImGuiWindowFlags _panel_flags = 0;

	float _topPanelHeight = 32.0f;
	float _leftPanelWidth = 300.0f;
	float _rightPanelWidth = 300.0f;
	float _panelMinWidth = 180.0f;
	
	ImVec2 _cameraPan = ImVec2(0.0f, 0.0f);
	float _cameraZoom = 1.0f;

	ImVec2 _mapPosition = ImVec2(0.0f, 0.0f);
	int _mapWidth = 32;
	int _mapHeight = 32;
	float _tileSize = 20.0f;
	std::vector<char> _mapData;

	SDL_Window* _window;
	SDL_GLContext _glContext;

	CursorMode _cursorMode = PLACING;
};