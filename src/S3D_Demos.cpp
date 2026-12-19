class Demo
{
public:
	virtual void Load(S3D_Renderer* renderer) {}
	virtual void Unload(S3D_Renderer* renderer) {}

	virtual void Update(S3D_Renderer* renderer) {}
	virtual void Draw(S3D_Renderer* renderer) {}
};

Vector3 ShadeSpiralSphere(S3D_Fragment fragment, const S3D_UniformData& uniform)
{
	return fragment.bc;
}

// Screen-space gradient
class Demo1 : public Demo
{
public:
	void Load(S3D_Renderer* renderer) final
	{
		S3D_LoadMeshSphere(&sphere);

		S3D_CameraLookAt(&camera,
			{ 0.0f, 0.0f, 10.0f },
			Vector3Zeros,
			Vector3UnitY);

		S3D_CameraPerspective(&camera, 90.0f,
			renderer->width / (float)renderer->height,
			0.01f, 1000.0f);

		startTime = (float)GetTime();
	}

	void Unload(S3D_Renderer* renderer) final
	{
		S3D_UnloadMesh(&sphere);
	}

	void Update(S3D_Renderer* renderer) final
	{
		S3D_ClearColor(renderer, BLACK);
		S3D_ClearDepth(renderer, 1.0f);

		float elapsed = (float)GetTime() - startTime;
		float t = fmodf(elapsed, 3.0f) / 3.0f;

		// Spiral inward over three seconds
		float radius = 13.0f * (1.0f - t);
		float angle = t * 4.0f * PI;

		float x = cosf(angle) * radius;
		float y = sinf(angle) * radius;

		Matrix world =
			MatrixScale(1.4f, 1.4f, 1.4f) *
			MatrixTranslate(x, y, 0.0f);

		Matrix view = S3D_CameraViewMatrix(camera);
		Matrix proj = S3D_CameraProjMatrix(camera);

		S3D_UniformData uniform{};
		uniform.world = world;
		uniform.normal =
			MatrixTranspose(MatrixInvert(Matrix3x3(world)));
		uniform.mvp = world * view * proj;

		S3D_DrawMesh(renderer, sphere, uniform,
			ShadeSpiralSphere);
	}

private:
	S3D_Mesh sphere;
	S3D_Camera camera;
	float startTime = 0.0f;
};

Vector3 ShadeCubeDiffuse(S3D_Fragment fragment,
	const S3D_UniformData& uniform)
{
	// Direction of incoming light: (0, 0, -1).
	// L points from the surface toward the light source.
	Vector3 L = { 0.0f, 0.0f, 1.0f };

	Vector3 N = Vector3Normalize(fragment.n);

	// Lambertian diffuse lighting.
	float diffuse = fmaxf(Vector3DotProduct(N, L), 0.0f);

	return uniform.light_color * diffuse;
}

// NDC circle
class Demo2 : public Demo
{
public:
	void Load(S3D_Renderer* renderer) final
	{
		S3D_LoadMeshCube(&cube);

		S3D_CameraLookAt(&camera,
			{ 0.0f, 0.0f, 10.0f },
			Vector3Zeros,
			Vector3UnitY);

		S3D_CameraPerspective(&camera, 90.0f,
			renderer->width / (float)renderer->height,
			0.01f, 1000.0f);
	}

	void Unload(S3D_Renderer* renderer) final
	{
		S3D_UnloadMesh(&cube);
	}

	void Update(S3D_Renderer* renderer) final
	{
		S3D_ClearColor(renderer, BLACK);
		S3D_ClearDepth(renderer, 1.0f);

		float time = (float)GetTime();

		// Continuously rotate around the Y-axis.
		Matrix world =
			MatrixScale(4.0f, 4.0f, 4.0f) *
			MatrixRotateY(time);

		Matrix view = S3D_CameraViewMatrix(camera);
		Matrix proj = S3D_CameraProjMatrix(camera);

		S3D_UniformData uniform{};
		uniform.world = world;
		uniform.normal =
			MatrixTranspose(MatrixInvert(Matrix3x3(world)));
		uniform.mvp = world * view * proj;

		// White directional light.
		uniform.light_color = Vector3Ones;

		S3D_DrawMesh(renderer, cube, uniform,
			ShadeCubeDiffuse);
	}

private:
	S3D_Mesh cube;
	S3D_Camera camera;
};


Vector3 ShadePhong(S3D_Fragment fragment,
	const S3D_UniformData& uniform)
{
	// Surface normal and direction toward the light.
	Vector3 N = Vector3Normalize(fragment.n);
	Vector3 lightVector = uniform.light_position - fragment.p;

	float distance = Vector3Length(lightVector);
	Vector3 L = Vector3Normalize(lightVector);

	// Point-light radius: 10 units.
	float attenuation = 1.0f - distance / 10.0f;
	attenuation = fmaxf(attenuation, 0.0f);
	attenuation *= attenuation;

	// Colour the model based on its normals.
	Vector3 baseColor = {
		fabsf(N.x),
		fabsf(N.y),
		fabsf(N.z)
	};



	// Ambient lighting: 0.25
	Vector3 ambient = baseColor * 0.25f;

	// Diffuse lighting: 0.75
	float diffuseAmount =
		fmaxf(Vector3DotProduct(N, L), 0.0f);

	Vector3 diffuse =
		baseColor * (0.75f * diffuseAmount * attenuation);

	// Specular lighting: 1.0
	Vector3 cameraPosition = { 0.0f, 0.0f, 10.0f };
	Vector3 V = Vector3Normalize(cameraPosition - fragment.p);

	// Reflection direction.
	Vector3 R = 2.0f * Vector3DotProduct(N, L) * N - L;

	float specularAmount = 0.0f;

	if (diffuseAmount > 0.0f)
	{
		specularAmount = powf(
			fmaxf(Vector3DotProduct(R, V), 0.0f),
			32.0f);
	}

	Vector3 specular =
		uniform.light_color *
		(1.0f * specularAmount * attenuation);

	return ambient + diffuse + specular;
}



Vector3 ShadeSpotlight(S3D_Fragment fragment,
	const S3D_UniformData& uniform)
{
	Vector3 N = Vector3Normalize(fragment.n);

	// Spotlight position and direction.
	Vector3 lightPosition = { 0.0f, 8.0f, 0.0f };
	Vector3 lightDirection = { 0.0f, -1.0f, 0.0f };

	// Direction from the light to the surface.
	Vector3 toFragment = fragment.p - lightPosition;
	float distance = Vector3Length(toFragment);

	if (distance >= 10.0f)
		return Vector3Zeros;

	Vector3 rayDirection = Vector3Normalize(toFragment);

	// 45-degree spotlight cutoff.
	float cutoff = cosf(45.0f * DEG2RAD);
	float theta = Vector3DotProduct(
		rayDirection, lightDirection);

	if (theta < cutoff)
		return Vector3Zeros;

	// Distance attenuation.
	float attenuation = 1.0f / (1.0f + 0.05f * distance * distance);

	// Diffuse illumination.
	Vector3 L = Vector3Normalize(
		lightPosition - fragment.p);

	float diffuse = fmaxf(
		Vector3DotProduct(N, L), 0.0f);

	// Add specular highlights.
	Vector3 cameraPosition = { 0.0f, 0.0f, 10.0f };
	Vector3 V = Vector3Normalize(
		cameraPosition - fragment.p);

	Vector3 R =
		2.0f * Vector3DotProduct(N, L) * N - L;

	float specular = 0.0f;
	if (diffuse > 0.0f)
	{
		specular = powf(
			fmaxf(Vector3DotProduct(R, V), 0.0f),
			24.0f);
	}

	// Purple crystal material.
	Vector3 materialColor = { 0.5f, 0.3f, 1.0f };

	Vector3 color =
		materialColor * diffuse * attenuation +
		Vector3Ones * specular * attenuation;

	return color;
}


// Lab 3
class Demo3 : public Demo
{
public:
	void Load(S3D_Renderer* renderer) final
	{
		S3D_LoadMeshObj(&mesh, "./assets/meshes/head.obj");

		S3D_CameraLookAt(&camera,
			{ 0.0f, 0.0f, 10.0f },
			Vector3Zeros,
			Vector3UnitY);

		S3D_CameraPerspective(&camera, 90.0f,
			renderer->width / (float)renderer->height,
			0.01f, 1000.0f);
	}

	void Unload(S3D_Renderer* renderer) final
	{
		S3D_UnloadMesh(&mesh);
	}

	void Update(S3D_Renderer* renderer) final
	{
		S3D_ClearColor(renderer, BLACK);
		S3D_ClearDepth(renderer, 1.0f);

		float time = (float)GetTime();

		// Animate light from Y = +10 to Y = -10.
		// Cosine is a sine wave with a phase offset.
		Vector3 lightPosition = {
			0.0f,
			10.0f * cosf(time),
			5.0f
		};

		Matrix world = MatrixScale(3.0f, 3.0f, 3.0f);

		Matrix view = S3D_CameraViewMatrix(camera);
		Matrix proj = S3D_CameraProjMatrix(camera);

		S3D_UniformData uniform{};

		uniform.world = world;
		uniform.normal =
			MatrixTranspose(MatrixInvert(Matrix3x3(world)));

		uniform.mvp = world * view * proj;

		uniform.light_position = lightPosition;
		uniform.light_color = Vector3Ones;

		S3D_DrawMesh(renderer, mesh, uniform, ShadePhong);
	}

private:
	S3D_Mesh mesh;
	S3D_Camera camera;
};



class Demo4 : public Demo
{
public:
	void Load(S3D_Renderer* renderer) final
	{
		S3D_LoadMeshObj(&mesh,
			"./assets/meshes/spotlight_crystal.obj");

		S3D_CameraLookAt(&camera,
			{ 0.0f, 0.0f, 10.0f },
			Vector3Zeros,
			Vector3UnitY);

		S3D_CameraPerspective(&camera, 90.0f,
			renderer->width / (float)renderer->height,
			0.01f, 1000.0f);
	}

	void Unload(S3D_Renderer* renderer) final
	{
		S3D_UnloadMesh(&mesh);
	}

	void Update(S3D_Renderer* renderer) final
	{
		S3D_ClearColor(renderer, BLACK);
		S3D_ClearDepth(renderer, 1.0f);

		// Slow rotation to show the lighting on each face.
		float time = (float)GetTime();

		Matrix world =
			MatrixScale(2.0f, 2.0f, 2.0f) *
			MatrixRotateY(time * 0.4f);

		Matrix view = S3D_CameraViewMatrix(camera);
		Matrix proj = S3D_CameraProjMatrix(camera);

		S3D_UniformData uniform{};
		uniform.world = world;
		uniform.normal =
			MatrixTranspose(MatrixInvert(Matrix3x3(world)));
		uniform.mvp = world * view * proj;

		uniform.light_position = { 0.0f, 8.0f, 0.0f };
		uniform.light_color = Vector3Ones;

		S3D_DrawMesh(renderer, mesh, uniform,
			ShadeSpotlight);
	}

private:
	S3D_Mesh mesh;
	S3D_Camera camera;
};


Vector3 ShadePlanet(S3D_Fragment fragment,
	const S3D_UniformData& uniform)
{
	Vector3 N = Vector3Normalize(fragment.n);
	Vector3 L = Vector3Normalize(
		uniform.light_position - fragment.p);

	float diffuse = fmaxf(Vector3DotProduct(N, L), 0.0f);

	// Ambient lighting keeps the dark sides visible.
	float brightness = 0.25f + diffuse * 0.75f;

	return uniform.light_color * brightness;
}

Vector3 ShadeSun(S3D_Fragment fragment,
	const S3D_UniformData& uniform)
{
	return uniform.light_color;
}

class Demo5 : public Demo
{
public:
	void Load(S3D_Renderer* renderer) final
	{
		S3D_LoadMeshSphere(&sphere);

		S3D_CameraLookAt(&camera,
			{ 0.0f, 0.0f, 10.0f },
			Vector3Zeros,
			Vector3UnitY);

		S3D_CameraPerspective(&camera, 70.0f,
			renderer->width / (float)renderer->height,
			0.01f, 1000.0f);
	}

	void Unload(S3D_Renderer* renderer) final
	{
		S3D_UnloadMesh(&sphere);
	}

	void DrawBody(S3D_Renderer* renderer,
		Matrix view, Matrix proj,
		Vector3 position, float size,
		Vector3 color, bool glowing = false)
	{
		Matrix world =
			MatrixScale(size, size, size) *
			MatrixTranslate(position.x, position.y, position.z);

		S3D_UniformData uniform{};
		uniform.world = world;
		uniform.normal =
			MatrixTranspose(MatrixInvert(Matrix3x3(world)));
		uniform.mvp = world * view * proj;
		uniform.light_position = Vector3Zeros;
		uniform.light_color = color;

		S3D_DrawMesh(renderer, sphere, uniform,
			glowing ? ShadeSun : ShadePlanet);
	}

	void DrawOrbit(S3D_Renderer* renderer,
		Matrix view, Matrix proj, float radius)
	{
		const int segments = 96;

		for (int i = 0; i < segments; i++)
		{
			float a = 2.0f * PI * i / segments;
			float b = 2.0f * PI * (i + 1) / segments;

			Vector3 p0 = {
				cosf(a) * radius,
				sinf(a) * radius,
				0.0f
			};

			Vector3 p1 = {
				cosf(b) * radius,
				sinf(b) * radius,
				0.0f
			};

			Vector3 ndc0 = MatrixPerspectiveDivide(p0, view * proj);
			Vector3 ndc1 = MatrixPerspectiveDivide(p1, view * proj);

			Vector2i s0 = S3D_NDCToScreen(renderer, ndc0);
			Vector2i s1 = S3D_NDCToScreen(renderer, ndc1);

			S3D_DrawLine(renderer,
				s0.x, s0.y, s1.x, s1.y, DARKGRAY);
		}
	}

	void Update(S3D_Renderer* renderer) final
	{
		S3D_ClearColor(renderer, BLACK);
		S3D_ClearDepth(renderer, 1.0f);

		float time = (float)GetTime();

		Matrix view = S3D_CameraViewMatrix(camera);
		Matrix proj = S3D_CameraProjMatrix(camera);

		// Draw orbital paths.
		DrawOrbit(renderer, view, proj, 2.0f);
		DrawOrbit(renderer, view, proj, 3.2f);
		DrawOrbit(renderer, view, proj, 4.5f);

		// Pulsating golden star.
		float pulse = 0.65f + sinf(time * 3.0f) * 0.07f;

		DrawBody(renderer, view, proj,
			Vector3Zeros, pulse,
			{ 1.0f, 0.75f, 0.12f }, true);

		// Red planet.
		Vector3 redPosition = {
			cosf(time * 1.2f) * 2.0f,
			sinf(time * 1.2f) * 2.0f,
			0.0f
		};

		DrawBody(renderer, view, proj,
			redPosition, 0.3f,
			{ 1.0f, 0.2f, 0.15f });

		// Blue planet.
		Vector3 bluePosition = {
			cosf(time * 0.65f + 1.5f) * 3.2f,
			sinf(time * 0.65f + 1.5f) * 3.2f,
			0.0f
		};

		DrawBody(renderer, view, proj,
			bluePosition, 0.45f,
			{ 0.15f, 0.5f, 1.0f });

		// Moon orbiting the blue planet.
		Vector3 moonPosition = {
			bluePosition.x + cosf(time * 3.0f) * 0.75f,
			bluePosition.y + sinf(time * 3.0f) * 0.75f,
			0.0f
		};

		DrawBody(renderer, view, proj,
			moonPosition, 0.12f,
			{ 0.8f, 0.8f, 0.9f });

		// Purple outer planet.
		Vector3 purplePosition = {
			cosf(time * 0.35f + 3.0f) * 4.5f,
			sinf(time * 0.35f + 3.0f) * 4.5f,
			0.0f
		};

		DrawBody(renderer, view, proj,
			purplePosition, 0.38f,
			{ 0.7f, 0.3f, 1.0f });
	}

private:
	S3D_Mesh sphere;
	S3D_Camera camera;
};

Vector3 ShadeBarycentric(S3D_Fragment fragment, const S3D_UniformData& uniform)
{
	Vector3 color = fragment.bc;
	return color;
}

Vector3 ShadePositions(S3D_Fragment fragment, const S3D_UniformData& uniform)
{
	Vector3 color = fragment.p;
	return color;
}

Vector3 ShadeNormals(S3D_Fragment fragment, const S3D_UniformData& uniform)
{
	Vector3 color = fragment.n;
	return color;
}

Vector3 ShadeTcoords(S3D_Fragment fragment, const S3D_UniformData& uniform)
{
	Vector3 color = { fragment.t.x, fragment.t.y, 0.0 };
	return color;
}

Vector3 ShadeTexture(S3D_Fragment fragment, const S3D_UniformData& uniform)
{
	Vector3 color = S3D_SampleImage(uniform.image, fragment.t.x, fragment.t.y);
	return color;
}

Vector3 ShadeLighting(S3D_Fragment fragment, const S3D_UniformData& uniform)
{
	// ***YOU NEED WAY MORE THAN THIS TO RECEIVE MARKS FOR LIGHTING IN ASSIGNMENT 2***
	Vector3 L = Vector3Normalize(uniform.light_position - fragment.p);
	float dotNL = fmaxf(Vector3DotProduct(fragment.n, L), 0.0f);

	Vector3 color = uniform.light_color * dotNL;
	return color;
}

Vector3 ShadeCustom(S3D_Fragment fragment, const S3D_UniformData& uniform)
{
	Vector3 L = Vector3Normalize(uniform.light_position - fragment.p);
	float dotNL = fmaxf(Vector3DotProduct(fragment.n, L), 0.0f);

	Vector3 light_color = uniform.light_color * dotNL;
	Vector3 texture_color = S3D_SampleImage(uniform.image, fragment.t.x, fragment.t.y);

	// Stay in drugs kids, don't do school (acid-trip shader)!
	Vector3 color = light_color * texture_color + uniform.light_color * 0.25f;
	return color;
}

class Demo6 : public Demo
{
public:
	void Load(S3D_Renderer* renderer) final
	{
		S3D_LoadMeshObj(&mesh, "./assets/meshes/head.obj");
		image = LoadImage("./assets/textures/head.png");
		assert(image.format == RL_PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
		ImageFlipVertical(&image);

		S3D_CameraLookAt(&camera, { 0.0f, 0.0f, 10.0f }, Vector3Zeros, Vector3UnitY);
		S3D_CameraPerspective(&camera, 90.0f, renderer->width / (float)renderer->height, 0.01f, 1000.0f);
	}

	void Unload(S3D_Renderer* renderer) final
	{
		UnloadImage(image);
		S3D_UnloadMesh(&mesh);
	}

	void Update(S3D_Renderer* renderer) final
	{
		static size_t shader_index = 4;
		if (IsKeyPressed(KEY_TAB))
			++shader_index %= shaders.size();
		S3D_FragmentShader shader = shaders[shader_index];

		S3D_ClearColor(renderer, WHITE);
		S3D_ClearDepth(renderer, 1.0f);
		S3D_CameraUpdate(&camera, 50.0f, 50.0f);

		float time = GetTime();
		Matrix view = S3D_CameraViewMatrix(camera);
		Matrix proj = S3D_CameraProjMatrix(camera);
		Matrix world = MatrixIdentity();
		Matrix mvp = world * view * proj;

		S3D_UniformData uniform{};
		uniform.world = world;
		uniform.normal = MatrixTranspose(MatrixInvert(Matrix3x3(world)));
		uniform.mvp = mvp;
		uniform.image = image;
		uniform.light_color = RainbowFade(time * 0.1f);//Vector3Ones;
		uniform.light_position = Vector3{ 0.0f, 5.0f, 5.0f } * MatrixRotateZ(100.0f * DEG2RAD * time);
		S3D_DrawMesh(renderer, mesh, uniform, shader);
	}

private:
	Image image;
	S3D_Mesh mesh;
	S3D_Camera camera;
	std::array<S3D_FragmentShader, 7> shaders
	{
		ShadeBarycentric,
		ShadePositions,
		ShadeNormals,
		ShadeTcoords,
		ShadeTexture,
		ShadeLighting,
		ShadeCustom
	};

	Vector3 Palette(float t, Vector3 a, Vector3 b, Vector3 c, Vector3 d)
	{
		//a + b * cosf(6.283185f * (c * t + d));
		Vector3 n{};
		n.x = cosf(6.283185f * (c.x * t + d.x));
		n.y = cosf(6.283185f * (c.y * t + d.y));
		n.z = cosf(6.283185f * (c.z * t + d.z));
		return a + b * n;
	}

	Vector3 RainbowFade(float t)
	{
		Vector3 a = { 0.500, 0.500, 0.500 };
		Vector3 b = { 0.500, 0.500, 0.500 };
		Vector3 c = { 3.138, 3.138, 3.138 };
		Vector3 d = { 1.000, 0.333, 0.667 };
		return Palette(t, a, b, c, d);
	}
};
