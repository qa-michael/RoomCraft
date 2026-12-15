# RoomCraft · Informe técnico

**Autoría** [Nombre y apellido] · **Curso** [Nombre del curso] · **Fecha de entrega** [Fecha]

## 1. Resumen

RoomCraft es un editor de escritorio para diseñar la distribución de una habitación en 3D. El usuario define las dimensiones del cuarto, coloca muebles de un catálogo, modifica sus acabados y configura una luz puntual. Puede inspeccionar el diseño desde tres cámaras y guardar el proyecto en JSON para continuar editándolo después.

El objetivo técnico es aplicar transformaciones 3D, proyecciones de cámara, iluminación, sombras y selección con el ratón en una aplicación interactiva. La implementación usa C++17, OpenGL 4.1 Core y Dear ImGui.

## 2. Alcance funcional

| Área | Funcionalidad implementada |
| --- | --- |
| Habitación | Ancho y largo entre 3 y 20 m, altura entre 2 y 6 m, color por pared, cinco acabados de piso, techo y cuadrícula opcionales. |
| Mobiliario | Catálogo de ocho modelos. Cada instancia se puede mover, girar sobre el eje vertical, escalar, duplicar, eliminar y personalizar desde el inspector. |
| Cámaras | Vista superior ortográfica, recorrido en primera persona y vista orbital en perspectiva. |
| Iluminación | Una luz puntual con posición, color, intensidad y atenuación ajustables, además de luz ambiente y sombras opcionales. |
| Proyectos | Creación de una habitación vacía, guardado y carga de archivos JSON y apertura de una escena de demostración. |

Los rangos y los recursos se definen en [Room.hpp](include/roomcraft/scene/Room.hpp) y [Scene.hpp](include/roomcraft/scene/Scene.hpp). Los controles se implementan en [EditorUI.cpp](src/ui/EditorUI.cpp).

## 3. Arquitectura

| Componente | Responsabilidad |
| --- | --- |
| `Application`, `Window` y `EditorUI` | Coordinan el ciclo de fotogramas, el contexto OpenGL y los paneles del editor. [Bucle principal](src/core/Application.cpp) · [Ventana](src/core/Window.cpp) · [Interfaz](src/ui/EditorUI.cpp) |
| `Scene` y `Catalog` | Mantienen el estado de la habitación, la luz, el catálogo y las instancias de muebles. [Modelo de escena](include/roomcraft/scene/Scene.hpp) |
| `Cameras`, `Input` y `SelectionManager` | Calculan la vista activa e interpretan los controles de cámara y la selección con el ratón. [Cámaras](src/camera/Camera.cpp) · [Entrada](src/core/Input.cpp) · [Selección](src/interaction/SelectionManager.cpp) |
| `Renderer` y `RenderTarget` | Convierten la escena en una textura de color que la interfaz muestra en la vista 3D. [Renderizador](src/rendering/Renderer.cpp) · [Framebuffer](src/rendering/RenderTarget.cpp) |
| `ProjectSerializer` | Traduce el estado del proyecto a JSON y valida los archivos al cargarlos. [Serialización](src/persistence/ProjectSerializer.cpp) |

La lógica de escena, cámaras, selección y persistencia se compila en `roomcraft_core`. Esto permite probarla sin crear una ventana. El editor añade el renderizador y la interfaz gráfica mediante objetivos separados de CMake. [CMakeLists.txt](CMakeLists.txt)

```mermaid
flowchart LR
    A[Entrada del usuario] --> B[Escena y cámara activa]
    B --> C[Renderizador OpenGL]
    C --> D[Textura de color del framebuffer]
    D --> E[Vista 3D en Dear ImGui]
    B <-->|Guardar y cargar| F[Proyecto JSON]
```

## 4. Implementación gráfica

### Geometría, transformaciones y cámaras

El sistema de coordenadas usa X para el ancho, Y para la altura y Z para el largo. El piso se ubica en `Y = 0`. Los muebles se leen de archivos OBJ con materiales MTL. El cargador agrupa los triángulos por material y calcula la caja envolvente del modelo. Cada vértice tiene posición, normal y coordenadas UV. Los búferes de vértices e índices (VBO y EBO) almacenan la malla y el VAO describe sus atributos para OpenGL. Los modelos y las texturas de piso se generan con un script de Python. [Carga de modelos](src/rendering/ModelData.cpp) · [Mallas](src/rendering/Mesh.cpp) · [Generador de recursos](scripts/generate_assets.py)

Cada mueble usa una matriz de modelo `M = T · Rᵧ · S`, que aplica escala, giro alrededor de Y y traslación, en ese orden. El shader de vértices calcula `P · V · M · p` para llevar un vértice local `p` al espacio de recorte. `V` es la matriz de vista y `P` la de proyección. La cámara superior usa proyección ortográfica para conservar la escala aparente con la distancia. Las cámaras orbital y en primera persona usan perspectiva para mostrar cambios de tamaño aparente según la profundidad. [Transformaciones](src/scene/Transform.cpp) · [Cámaras](src/camera/Camera.cpp) · [Shader de vértices](shaders/lighting.vert)

### Selección y arrastre

El editor convierte las coordenadas del cursor dentro de la vista 3D en un rayo del mundo mediante las matrices inversas de proyección y vista. Luego transforma ese rayo al espacio local de cada mueble y calcula la intersección con su caja envolvente alineada con los ejes (AABB). Si hay varios impactos, selecciona el de menor distancia. [Desproyección e intersección](src/interaction/RayCasting.cpp) · [Selección](src/interaction/SelectionManager.cpp)

Durante el arrastre, el cruce del rayo con `Y = 0` determina el desplazamiento en X y Z. El manipulador conserva el desplazamiento entre el punto de agarre y la posición del mueble para evitar saltos al iniciar el movimiento. La escena ajusta la escala y la posición cuando es necesario para mantener la caja transformada dentro de los límites de la habitación y el mueble apoyado en el piso. [Arrastre](src/interaction/ObjectManipulator.cpp) · [Restricciones](src/scene/Scene.cpp)

### Iluminación, sombras y presentación

1. **Mapa de sombras.** Con la luz y las sombras activadas, el renderizador genera un mapa cúbico de profundidad desde la posición de la luz en seis direcciones. Lo reutiliza mientras se mantengan la geometría, la posición de la luz, las dimensiones y el estado del techo. [Mapa cúbico](src/rendering/ShadowMap.cpp) · [Renderizador](src/rendering/Renderer.cpp)
2. **Dibujo de la escena.** OpenGL rasteriza los triángulos y usa la prueba de profundidad para resolver la visibilidad. El renderizador descarta caras traseras durante el dibujo de la mayor parte de la geometría opaca. El shader calcula luz ambiente, difusión lambertiana y reflejos Blinn–Phong. La luz puntual pierde intensidad con la distancia y el shader promedia nueve comparaciones de profundidad mediante *percentage-closer filtering* (PCF) para suavizar los bordes de las sombras. [Renderizador](src/rendering/Renderer.cpp) · [Shader de iluminación](shaders/lighting.frag)
3. **Texturas y salida.** El piso repite sus coordenadas UV según el tamaño de la habitación y usa mipmaps para reducir el parpadeo a distancia. El shader calcula la iluminación en espacio lineal y codifica el color final en sRGB. La escena se dibuja en un framebuffer fuera de pantalla con una textura de color y un búfer de profundidad. Dear ImGui presenta esa textura en el panel **Vista 3D**. [Texturas](src/rendering/Texture.cpp) · [Framebuffer](src/rendering/RenderTarget.cpp) · [Interfaz](src/ui/EditorUI.cpp)

## 5. Persistencia del diseño

El formato JSON, actualmente en versión `1`, guarda dimensiones y acabados de la habitación, configuración de luz, estado de las cámaras y una lista de muebles con identificador, clave de catálogo, transformación y acabado. La clave de catálogo referencia los recursos incluidos en el proyecto. [Archivo de demostración](examples/demo_room.json)

El guardado escribe primero en un archivo temporal y luego lo renombra a la ruta de destino. La carga verifica la versión, los tipos de datos, los rangos y los identificadores. El editor conserva la escena y las cámaras activas si la validación falla. [ProjectSerializer.cpp](src/persistence/ProjectSerializer.cpp) · [Scene.cpp](src/scene/Scene.cpp)

## 6. Compilación y uso

Se requiere CMake 3.24 o posterior, un compilador con C++17, Python 3 con Jinja2 para generar GLAD y una sesión gráfica que pueda crear un contexto OpenGL 4.1 Core. La configuración inicial requiere acceso a las dependencias que CMake descarga mediante `FetchContent`. [CMakeLists.txt](CMakeLists.txt)

Desde la raíz del proyecto, con un generador de configuración única como Unix Makefiles o Ninja, ejecuta estos comandos.

```bash
cmake -S . -B build
cmake --build build --target RoomCraft
./build/RoomCraft
```

| Dependencia | Versión | Uso |
| --- | --- | --- |
| OpenGL / GLSL | 4.1 Core / 4.10 | Renderizado y shaders. |
| GLFW / GLAD | 3.4 / 2.0.8 | Ventana, contexto gráfico y carga de funciones de OpenGL. |
| Dear ImGui | 1.91.9b | Barra de herramientas, catálogo, inspector y vista 3D. |
| GLM | 1.0.1 | Vectores, matrices y proyecciones. |
| tinyobjloader / stb_image | 2.0.0rc13 / `f056911` de stb | Lectura de modelos OBJ/MTL y texturas PNG. |
| nlohmann/json | 3.11.3 | Guardado y carga de proyectos. |

## 7. Pruebas y demostración

| Suite | Qué verifica |
| --- | --- |
| `roomcraft_core` | Ocho casos de transformaciones, intersecciones, selección, desproyección, arrastre, límites de movimiento y persistencia. Incluye el ciclo de guardado y recarga, y el rechazo de archivos inválidos sin perder la escena activa. [Pruebas del núcleo](tests/core_tests.cpp) |
| `roomcraft_rendering` | Compara píxeles con sombras activadas y desactivadas. También verifica que mover la luz o un mueble altera las sombras, que las cámaras producen vistas distintas y que cambiar el piso modifica la imagen. Requiere una sesión gráfica OpenGL. [Pruebas de renderizado](tests/render_tests.cpp) |

Para compilar y ejecutar ambas suites con CTest, usa los siguientes comandos. La suite gráfica es optativa y se habilita con `ROOMCRAFT_TEST_OPENGL`. [Configuración de pruebas](CMakeLists.txt)

```bash
cmake -S . -B build -DBUILD_TESTING=ON -DROOMCRAFT_TEST_OPENGL=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

La compilación y las dos suites de CTest pasaron en macOS sobre Apple Silicon, con un contexto OpenGL 4.1 en la prueba gráfica.

### Demostración para la clase

1. Abre RoomCraft. La [escena de demostración](examples/demo_room.json) carga los ocho muebles del catálogo. Pulsa `1`, `2` y `3` para alternar entre vista superior, primera persona y vista orbital.
2. En vista superior, arrastra un mueble hacia una pared y gíralo con `Q` o `E`. Observa cómo se ajusta su posición para mantenerlo dentro del cuarto.
3. En la pestaña **Luz** del inspector, cambia la posición de la luz y alterna **Sombras**. Observa cómo cambia la proyección de las sombras sobre el piso.
4. Usa **Guardar** para crear un archivo JSON nuevo. Cambia la cámara y mueve el mueble otra vez. Abre el archivo con **Cargar** y comprueba que se recuperan la posición, la iluminación y la cámara guardadas.

## 8. Limitaciones y conclusión

La selección evalúa la caja envolvente de cada mueble, de modo que un clic puede seleccionar una zona vacía de la caja. Los límites de la habitación restringen la colocación, pero los muebles pueden solaparse entre sí. El renderizador admite una sola luz puntual y el cálculo de sombras requiere seis pasadas de profundidad cuando cambia la escena que las proyecta. [Selección](src/interaction/SelectionManager.cpp) · [Restricciones](src/scene/Scene.cpp) · [Renderizado de sombras](src/rendering/Renderer.cpp)

RoomCraft reúne en un mismo ejercicio la transformación de geometría, la generación de una imagen 3D, la interacción mediante rayos y la conservación del estado en un archivo. La habitación de demostración permite observar cómo una edición cambia la escena y su imagen, y comprobar que ese diseño se puede recuperar después de guardarlo.

Para localizar clases y métodos por módulo, consulta [Funciones principales de RoomCraft](FUNCIONES_PRINCIPALES.md).
