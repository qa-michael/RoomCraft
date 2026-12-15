# Funciones principales de RoomCraft

RoomCraft es un editor de habitaciones en 3D escrito en C++17. Permite ajustar las dimensiones de una habitación, colocar muebles, cambiar los materiales y la iluminación, y guardar el diseño en un archivo JSON. Usa GLFW para la ventana, Dear ImGui para los controles y OpenGL 4.1 para dibujar la escena.

## Arranque y ciclo principal

- `main()` localiza los recursos del proyecto, crea una instancia de `Application` y llama a `run()`. Si falla el arranque o la ejecución, imprime el error en la terminal. [src/main.cpp](src/main.cpp)
- `Window::Window()` inicializa GLFW, crea la ventana con un contexto OpenGL y carga las funciones gráficas mediante GLAD. `Window::swapBuffers()` presenta el fotograma terminado. [src/core/Window.cpp](src/core/Window.cpp)
- `Application::Application()` prepara la ventana, el catálogo, la escena, el renderizador y la interfaz. Al iniciar, abre la [habitación de demostración](examples/demo_room.json) con `ProjectSerializer::load()`. [src/core/Application.cpp](src/core/Application.cpp)
- `Application::run()` procesa los eventos, construye la interfaz, atiende los diálogos del proyecto y actualiza los controles. Luego renderiza la escena a una textura y presenta la interfaz con esa imagen. El ciclo se repite mientras la ventana siga abierta. [src/core/Application.cpp](src/core/Application.cpp)

## Habitación y muebles

`Scene` reúne la habitación, la luz y los muebles colocados. Cada mueble tiene un identificador, un modelo del catálogo, una transformación y un acabado. La habitación usa X para el ancho, Y para la altura y Z para el largo. El piso está en `Y = 0`. [Scene.hpp](include/roomcraft/scene/Scene.hpp) · [Room.hpp](include/roomcraft/scene/Room.hpp)

- `Catalog::Catalog()` carga los modelos `.obj` desde `assets/models/`. `Catalog::index()` convierte una clave como `chair` en el índice del modelo, que usa la escena al cargar un proyecto. [src/scene/Scene.cpp](src/scene/Scene.cpp)
- `Scene::add()` coloca un mueble en una posición X/Z y le asigna un identificador. `Scene::duplicate()` copia el mueble con un identificador nuevo y desplaza la copia un poco. `Scene::remove()` elimina el mueble indicado. [src/scene/Scene.cpp](src/scene/Scene.cpp)
- `Scene::setTransform()` actualiza la posición, el giro y la escala. Usa `Scene::constrain()` para ajustar la transformación a las dimensiones de la habitación y mantener el mueble apoyado en el piso. `Scene::resize()` vuelve a aplicar esos límites a todos los muebles cuando cambia el tamaño del cuarto. [src/scene/Scene.cpp](src/scene/Scene.cpp)
- `Scene::setFinish()` guarda el tinte y los parámetros del acabado de un mueble. [src/scene/Scene.cpp](src/scene/Scene.cpp)
- `Transform::matrix()` construye la matriz que aplica escala, giro sobre Y y traslación, en ese orden. `transformBounds()` calcula los límites del modelo transformando las ocho esquinas de su caja envolvente. [src/scene/Transform.cpp](src/scene/Transform.cpp)

## Controles, cámaras y selección

- `Input::update()` procesa el teclado y el ratón. Gestiona atajos, cambios de cámara, selección y arrastre en la vista 3D. `Input::cancel()` termina el arrastre o el giro y libera el cursor si estaba capturado. [src/core/Input.cpp](src/core/Input.cpp)
- `Cameras::frame()` obtiene las matrices de vista y proyección de la cámara activa. La vista superior es ortográfica. Primera persona y orbital usan perspectiva. `Cameras::drag()` desplaza la vista superior o cambia el ángulo de las otras cámaras. `Cameras::scroll()` ajusta el zoom o, en primera persona, el campo de visión. [src/camera/Camera.cpp](src/camera/Camera.cpp)
- `makeWorldRay()` convierte la posición del cursor en un rayo en coordenadas 3D usando las matrices de la cámara. `intersectAabb()` calcula dónde el rayo entra en una caja envolvente y `intersectFloor()` encuentra el punto donde cruza el piso. [src/interaction/RayCasting.cpp](src/interaction/RayCasting.cpp)
- `SelectionManager::pick()` transforma el rayo al espacio local de cada mueble, comprueba si cruza la caja envolvente del modelo y devuelve el identificador del mueble más cercano que intersecta. [src/interaction/SelectionManager.cpp](src/interaction/SelectionManager.cpp)
- `ObjectManipulator::begin()` guarda la diferencia en X/Z entre el punto del piso bajo el cursor y la posición del mueble. `update()` usa esa diferencia para mantener el punto de agarre durante el arrastre y pasa la nueva posición a `Scene::setTransform()`. `rotate()` usa el mismo método de la escena para aplicar el giro. [src/interaction/ObjectManipulator.cpp](src/interaction/ObjectManipulator.cpp)

## Interfaz y renderizado

- `EditorUI::draw()` construye la barra de herramientas, el catálogo, el inspector y la vista 3D. Muestra la textura de la escena y devuelve la posición y el tamaño de la vista, junto con un indicador de si el cursor está encima. `roomPanel()`, `objectPanel()` y `lightPanel()` presentan los controles de la habitación, el mueble seleccionado y la luz. [src/ui/EditorUI.cpp](src/ui/EditorUI.cpp)
- `ModelData::load()` lee la geometría y los materiales de un modelo OBJ, agrupa los triángulos por material y calcula su caja envolvente. El renderizador usa esa geometría para dibujar y la lógica de la escena usa la caja para colocar y seleccionar muebles. [src/rendering/ModelData.cpp](src/rendering/ModelData.cpp)
- `Renderer::render()` obtiene la vista de la cámara y dibuja el piso, las paredes visibles, el techo cuando corresponde y los muebles. `RenderTarget::bind()` prepara el framebuffer y ajusta el tamaño de la textura de color que muestra el editor. [src/rendering/Renderer.cpp](src/rendering/Renderer.cpp) · [src/rendering/RenderTarget.cpp](src/rendering/RenderTarget.cpp)
- `Renderer::drawShadowFaces()` genera un mapa de profundidad de seis caras alrededor de la luz puntual. Reutiliza el mapa si la geometría, la posición de la luz, el tamaño de la habitación y el estado del techo coinciden con los de la última generación. `drawLit()` envía el material y el acabado al shader de iluminación. `drawOverlays()` dibuja la cuadrícula, el contorno del mueble seleccionado y el marcador de la luz. [src/rendering/Renderer.cpp](src/rendering/Renderer.cpp) · [shaders/lighting.frag](shaders/lighting.frag)

## Guardado y carga de proyectos

- `EditorUI::projectDialog()` gestiona la creación de una habitación vacía, el guardado, la carga de un archivo JSON y la apertura de la demostración. Cuando se reemplaza la escena, borra la selección y `Application::run()` cancela la interacción activa e invalida el mapa de sombras. [src/ui/EditorUI.cpp](src/ui/EditorUI.cpp) · [src/core/Application.cpp](src/core/Application.cpp)
- `ProjectSerializer::save()` convierte la habitación, la luz, las cámaras y los muebles en JSON con un número de versión. Escribe el contenido en un archivo temporal y luego lo renombra a la ruta de destino. [src/persistence/ProjectSerializer.cpp](src/persistence/ProjectSerializer.cpp)
- `ProjectSerializer::load()` verifica la versión y construye una escena provisional a partir del JSON. `Scene::restore()` comprueba los identificadores de los muebles y ajusta sus transformaciones. La escena y las cámaras activas se reemplazan solo después de validar el proyecto completo. [src/persistence/ProjectSerializer.cpp](src/persistence/ProjectSerializer.cpp) · [src/scene/Scene.cpp](src/scene/Scene.cpp)
