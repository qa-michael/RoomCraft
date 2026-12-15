# RoomCraft

RoomCraft es un editor de habitaciones en 3D. Permite ajustar las dimensiones del cuarto, colocar y personalizar muebles, configurar la iluminación y guardar el diseño en JSON.

## Compilar y ejecutar

Para compilar el editor necesitas CMake 3.24 o posterior, un compilador con soporte para C++17 y Python 3 con Jinja2 para generar el cargador de OpenGL. Para ejecutarlo necesitas un contexto OpenGL 4.1 Core.

```bash
cmake -S . -B build
cmake --build build --target RoomCraft
./build/RoomCraft
```

Si ya tienes el ejecutable, basta con `./build/RoomCraft` desde la raíz del proyecto. El editor abre la [habitación de demostración](examples/demo_room.json) al arrancar.

## Conceptos de computación gráfica

- **Geometría y mallas indexadas.** Los muebles se cargan desde archivos OBJ y se agrupan por material. Cada vértice incluye posición, normal y coordenadas UV. OpenGL dibuja los triángulos a partir de búferes de vértices e índices (VBO y EBO), con el formato de atributos definido en un VAO. [Carga de modelos](src/rendering/ModelData.cpp) · [Mallas](src/rendering/Mesh.cpp)
- **Transformaciones y cámaras.** La matriz de modelo aplica escala, rotación sobre Y y traslación. El shader de vértices usa las matrices de modelo, vista y proyección para llevar la geometría del espacio local al espacio de recorte. La cámara superior usa proyección ortográfica. Las cámaras orbital y en primera persona usan perspectiva. [Transformaciones](src/scene/Transform.cpp) · [Cámaras](src/camera/Camera.cpp) · [Shader de vértices](shaders/lighting.vert)
- **Rasterización, profundidad y caras traseras.** OpenGL convierte los triángulos en fragmentos. La prueba de profundidad determina qué superficies quedan visibles cuando se superponen, y el descarte de caras traseras evita dibujar las caras orientadas en sentido opuesto a la vista durante el renderizado de la geometría opaca. [Renderizador](src/rendering/Renderer.cpp)
- **Texturas y espacio de color.** El piso usa coordenadas UV repetidas según sus dimensiones. Los mipmaps ayudan a reducir el parpadeo de las texturas a distancia. Las texturas sRGB se leen en espacio lineal para calcular la iluminación, y el shader convierte el color final de vuelta a sRGB. [Texturas](src/rendering/Texture.cpp) · [Renderizador](src/rendering/Renderer.cpp) · [Shader de fragmentos](shaders/lighting.frag)
- **Iluminación y materiales.** El shader de fragmentos combina luz ambiente, difusión lambertiana y reflejos especulares Blinn–Phong. La intensidad de la luz puntual se atenúa con la distancia. Cada mueble puede ajustar el tinte y los parámetros del acabado que modifican su respuesta a la luz. [Shader de fragmentos](shaders/lighting.frag) · [Materiales](include/roomcraft/rendering/Material.hpp)
- **Sombras omnidireccionales.** La escena se dibuja desde la posición de la luz en seis direcciones para construir un mapa cúbico de profundidad. El shader compara la distancia de cada fragmento a la luz con las distancias almacenadas y promedia nueve comparaciones mediante PCF para suavizar los bordes de las sombras. [Mapa de sombras](src/rendering/ShadowMap.cpp) · [Shader de profundidad](shaders/shadow.frag) · [Shader de fragmentos](shaders/lighting.frag)
- **Renderizado a textura.** La escena se dibuja en un framebuffer fuera de pantalla (FBO) con una textura de color y un búfer de profundidad. Dear ImGui muestra esa textura en el panel de la vista 3D. [Framebuffer](src/rendering/RenderTarget.cpp) · [Interfaz](src/ui/EditorUI.cpp)
- **Selección mediante rayos.** Las matrices inversas de vista y proyección convierten el cursor en un rayo 3D. El editor selecciona el mueble más cercano cuya caja envolvente local intersecta el rayo. Durante el arrastre, la intersección con el plano del piso determina la nueva posición en X/Z. [Rayos](src/interaction/RayCasting.cpp) · [Selección](src/interaction/SelectionManager.cpp) · [Arrastre](src/interaction/ObjectManipulator.cpp)
- **Generación procedural de recursos.** Un script de Python construye los modelos OBJ/MTL del catálogo y genera texturas PNG de piso que se pueden repetir sin uniones visibles. [Generador de recursos](scripts/generate_assets.py)

## Stack y librerías

| Tecnología o librería | Versión | Uso en RoomCraft |
| --- | --- | --- |
| C++ | C++17 | Implementación del editor y de la lógica de la escena. |
| OpenGL y GLSL | OpenGL 4.1 Core y GLSL 4.10 | Renderizado en GPU y shaders de iluminación, sombras y elementos de la vista. |
| GLFW | 3.4 | Ventana, contexto OpenGL y eventos de teclado y ratón. |
| GLAD | 2.0.8 | Generación y carga de las funciones de OpenGL. |
| Dear ImGui | 1.91.9b | Controles, catálogo, inspector y diálogos del editor. |
| GLM | 1.0.1 | Vectores, matrices, transformaciones y proyecciones. |
| tinyobjloader | v2.0.0rc13 | Lectura de modelos OBJ y sus materiales MTL. |
| stb_image | `f056911` (commit de `stb`) | Decodificación de texturas PNG. |
| nlohmann/json | 3.11.3 | Lectura y escritura de los proyectos JSON. |
| CMake, FetchContent y CTest | CMake 3.24 como mínimo | Configuración de la compilación, descarga de dependencias y ejecución de pruebas. |
| Python y Jinja2 | Python 3 | Generación del cargador GLAD durante la compilación. El script de recursos usa la biblioteca estándar de Python. |

Las versiones de las dependencias de C++ están fijadas en [CMakeLists.txt](CMakeLists.txt).

Para ver cómo se conectan los módulos y dónde se implementan sus funciones, consulta [Funciones principales de RoomCraft](FUNCIONES_PRINCIPALES.md).
