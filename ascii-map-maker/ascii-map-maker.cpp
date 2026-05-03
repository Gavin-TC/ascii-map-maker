#define SDL_MAIN_HANDLED
#include "ascii-map-maker.h"
#include "app.h"

using namespace std;

int main()
{
	App* app = new App("ASCII Map Maker", 1280, 720);

	if (app->Initialize()) {
		app->Run();
	}

	return 0;
}
