#include "S3D.cpp"

enum DemoType
{
	DEMO_01_Barycentric_Spiral_Sphere,
	DEMO_02_Rotating_Diffuse_Cube,
	DEMO_03_Phong_Point_Lighting,
	DEMO_04_Crystal_Spotlight,
	DEMO_05_Animated_Solar_System,
	DEMO_06_Original_Rasterization_Demo,
	DEMO_TYPE_COUNT
};

struct App
{
	Demo* demos[DEMO_TYPE_COUNT];
	int demo_index;

	S3D_Renderer renderer;
	Texture framebuffer;
};

void AppInit(App* app);
void AppQuit(App* app);

void AppDrawDemosList(App* app);

const char* GetDemoName(int demo_index);
const char* GetDemoNames();

int main()
{
	App app{};
	AppInit(&app);
	
	//Code to change demos with keyboard input 1-5
	while (!WindowShouldClose())
	{
		int new_demo = app.demo_index;

		if (IsKeyPressed(KEY_ONE))   new_demo = 0;
		if (IsKeyPressed(KEY_TWO))   new_demo = 1;
		if (IsKeyPressed(KEY_THREE)) new_demo = 2;
		if (IsKeyPressed(KEY_FOUR))  new_demo = 3;
		if (IsKeyPressed(KEY_FIVE))  new_demo = 4;

		if (new_demo != app.demo_index)
		{
			app.demos[app.demo_index]->Unload(&app.renderer);

			app.demo_index = new_demo;

			app.demos[app.demo_index]->Load(&app.renderer);

			SetWindowTitle(GetDemoName(app.demo_index));
		}

		Demo* demo = app.demos[app.demo_index];
		demo->Update(&app.renderer);
		ImageFlipVertical(&app.renderer.color_buffer);

		BeginDrawing();
			ClearBackground(BLACK);
			UpdateTexture(app.framebuffer, app.renderer.color_buffer.data);
			DrawTexture(app.framebuffer, 0, 0, WHITE);
			demo->Draw(&app.renderer);
			AppDrawDemosList(&app);
			DrawFPS(680, 10);
		EndDrawing();
	}

	AppQuit(&app);
	return 0;
}

void AppInit(App* app)
{
	SetConfigFlags(FLAG_VSYNC_HINT | FLAG_WINDOW_HIGHDPI);
	InitWindow(768, 768, "s3d-lite");
	SetTargetFPS(GetMonitorRefreshRate(GetCurrentMonitor()));

	{
		S3D_Renderer& renderer = app->renderer;
		renderer.width = GetScreenWidth();
		renderer.height = GetScreenHeight();

		renderer.color_buffer = GenImageColor(renderer.width, renderer.height, BLACK);
		renderer.depth_buffer = GenImageColor(renderer.width, renderer.height, BLANK);
		
		app->framebuffer = LoadTextureFromImage(renderer.color_buffer);
	}

	{
		Demo** demos = app->demos;
		demos[DEMO_01_Barycentric_Spiral_Sphere] = new Demo1;
		demos[DEMO_02_Rotating_Diffuse_Cube] = new Demo2;
		demos[DEMO_03_Phong_Point_Lighting] = new Demo3;
		demos[DEMO_04_Crystal_Spotlight] = new Demo4;
		demos[DEMO_05_Animated_Solar_System] = new Demo5;
		demos[DEMO_06_Original_Rasterization_Demo] = new Demo6;
	}

	app->demo_index = DEMO_01_Barycentric_Spiral_Sphere;
	app->demos[app->demo_index]->Load(&app->renderer);
	SetWindowTitle(GetDemoName(app->demo_index));
}

void AppQuit(App* app)
{
	app->demos[app->demo_index]->Unload(&app->renderer);
	for (int i = 0; i < DEMO_TYPE_COUNT; i++)
	{
		delete app->demos[i];
	}

	UnloadTexture(app->framebuffer);
	UnloadImage(app->renderer.color_buffer);
	CloseWindow();
}

void AppDrawDemosList(App* app)
{
	static bool demo_select = false;
	if (IsKeyPressed(KEY_GRAVE)) demo_select = !demo_select;

	if (demo_select)
	{
		static int scroll = 0;
		int demo_index = app->demo_index;

		Rectangle rec;
		rec.width = 160.0f;
		rec.height = 160.0f;
		rec.x = 10.0f;
		rec.y = GetScreenHeight() - rec.height;
		GuiListView(rec, GetDemoNames(), &scroll, &demo_index);

		if (demo_index != -1 && demo_index != app->demo_index)
		{
			// Unload the CURRENT demo first.
			app->demos[app->demo_index]->Unload(&app->renderer);

			// Switch to the selected demo.
			app->demo_index = demo_index;

			// Load the NEW demo.
			app->demos[app->demo_index]->Load(&app->renderer);

			SetWindowTitle(GetDemoName(app->demo_index));

			demo_select = false;
		}
	}
}

const char* GetDemoName(int demo_index)
{
	static int count = 0;
	static char** demo_names_split = TextSplit(GetDemoNames(), ';', &count);
	assert(count == DEMO_TYPE_COUNT);

	char* demo_name = demo_names_split[demo_index];
	return demo_name;
}


const char* GetDemoNames()
{
	static const char* demo_names =
		"01: Barycentric Spiral Sphere;"
		"02: Rotating Diffuse Cube;"
		"03: Phong Point Lighting;"
		"04: Crystal Spotlight;"
		"05: Animated Solar System;"
		"06: Original Rasterization Demo";

	return demo_names;
}

