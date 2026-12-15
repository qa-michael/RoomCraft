#include "roomcraft/ui/EditorUI.hpp"

#include "roomcraft/persistence/ProjectSerializer.hpp"

#include <GLFW/glfw3.h>
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cstdio>
#include <stdexcept>

namespace rc {
namespace {

const ImVec4 ink{.92f, .93f, .88f, 1};
const ImVec4 muted{.68f, .73f, .68f, 1};
const ImVec4 accent{.74f, .82f, .62f, 1};
const ImVec4 panelColor{.105f, .129f, .116f, 1};
const ImVec4 chrome{.080f, .100f, .091f, 1};
const ImVec4 frame{.15f, .183f, .163f, 1};
const ImVec4 lineColor{.22f, .26f, .23f, 1};
const ImVec4 active{.27f, .36f, .24f, 1};
const ImVec4 hover{.22f, .29f, .21f, 1};

constexpr ImGuiWindowFlags fixed = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                   ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove |
                                   ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;
constexpr ImGuiSliderFlags clamp = ImGuiSliderFlags_AlwaysClamp;

void theme() {
    auto& s = ImGui::GetStyle();
    s.WindowRounding = 9;
    s.WindowPadding = ImVec2(15, 13);
    s.WindowBorderSize = 1;
    s.FramePadding = ImVec2(9, 6);
    s.FrameRounding = 5;
    s.PopupRounding = 8;
    s.ItemSpacing = ImVec2(8, 9);
    s.ScrollbarRounding = 6;
    s.ScrollbarSize = 9;
    s.TabRounding = 5;
    s.TabBarBorderSize = 1;
    s.Colors[ImGuiCol_Text] = ink;
    s.Colors[ImGuiCol_TextDisabled] = muted;
    s.Colors[ImGuiCol_WindowBg] = panelColor;
    s.Colors[ImGuiCol_PopupBg] = panelColor;
    s.Colors[ImGuiCol_Border] = lineColor;
    s.Colors[ImGuiCol_FrameBg] = frame;
    s.Colors[ImGuiCol_FrameBgHovered] = hover;
    s.Colors[ImGuiCol_FrameBgActive] = active;
    s.Colors[ImGuiCol_Button] = frame;
    s.Colors[ImGuiCol_ButtonHovered] = hover;
    s.Colors[ImGuiCol_ButtonActive] = active;
    s.Colors[ImGuiCol_CheckMark] = accent;
    s.Colors[ImGuiCol_Header] = frame;
    s.Colors[ImGuiCol_HeaderHovered] = hover;
    s.Colors[ImGuiCol_HeaderActive] = active;
    s.Colors[ImGuiCol_Tab] = frame;
    s.Colors[ImGuiCol_TabHovered] = hover;
    s.Colors[ImGuiCol_TabSelected] = active;
    s.Colors[ImGuiCol_TabSelectedOverline] = accent;
    s.Colors[ImGuiCol_Separator] = lineColor;
    s.Colors[ImGuiCol_SliderGrab] = accent;
    s.Colors[ImGuiCol_SliderGrabActive] = accent;
    s.Colors[ImGuiCol_TextSelectedBg] = active;
    s.Colors[ImGuiCol_NavCursor] = accent;
    s.Colors[ImGuiCol_ScrollbarBg] = panelColor;
    s.Colors[ImGuiCol_ScrollbarGrab] = lineColor;
    s.Colors[ImGuiCol_ScrollbarGrabHovered] = hover;
    s.Colors[ImGuiCol_ScrollbarGrabActive] = active;
}

void placement(float x, float y, float width, float height) {
    ImGui::SetNextWindowPos(ImVec2(x, y));
    ImGui::SetNextWindowSize(ImVec2(width, height));
}

bool toggleButton(const char* label, bool selected) {
    if (selected) {
        ImGui::PushStyleColor(ImGuiCol_Button, active);
        ImGui::PushStyleColor(ImGuiCol_Text, accent);
    }
    const bool clicked = ImGui::Button(label);
    if (selected) ImGui::PopStyleColor(2);
    return clicked;
}

void heading(ImFont* font, const char* title) {
    ImGui::PushFont(font);
    ImGui::TextUnformatted(title);
    ImGui::PopFont();
}

bool floatField(const char* label, float& value, float speed, float min, float max, const char* format) {
    ImGui::PushID(label);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    ImGui::SameLine();
    ImGui::SetCursorPosX(ImGui::GetWindowContentRegionMax().x - 93.0f);
    ImGui::SetNextItemWidth(93.0f);
    const bool changed = ImGui::DragFloat("##valor", &value, speed, min, max, format, clamp);
    ImGui::PopID();
    return changed;
}

void icon(std::size_t index, ImDrawList* draw, ImVec2 origin, ImU32 color) {
    auto p = [origin](float x, float y) { return ImVec2(origin.x + x, origin.y + y); };
    auto l = [&](float x, float y, float xx, float yy) { draw->AddLine(p(x,y), p(xx,yy), color, 1.55f); };
    auto box = [&](float x, float y, float xx, float yy) { draw->AddRect(p(x,y), p(xx,yy), color, 2.0f); };
    switch (index) {
        case 0:
            box(4, 12, 26, 20); box(6, 8, 14, 12); l(4, 7, 4, 23); l(26, 20, 26, 23);
            break;
        case 1:
            box(4, 10, 26, 14); l(6, 14, 6, 24); l(24, 14, 24, 24); box(16, 14, 24, 19);
            break;
        case 2:
            box(12, 5, 23, 14); box(7, 14, 23, 18); l(8, 18, 8, 25); l(22, 18, 22, 25);
            break;
        case 3:
            box(7, 8, 23, 16); box(4, 13, 8, 21); box(22, 13, 26, 21);
            l(8, 16, 22, 16); l(8, 21, 22, 21); l(6, 21, 6, 24); l(24, 21, 24, 24);
            break;
        case 4:
            draw->AddEllipse(p(15,12), ImVec2(11,4), color, 0, 20, 1.5f);
            l(15, 16, 15, 23); l(10, 23, 20, 23);
            break;
        case 5:
            box(7, 5, 23, 24); l(7, 11, 23, 11); l(7, 17, 23, 17); l(12, 12, 12, 17);
            break;
        case 6:
            l(11, 6, 19, 6); l(11, 6, 7, 14); l(19, 6, 23, 14); l(7, 14, 23, 14);
            l(15, 14, 15, 24); l(10, 24, 20, 24);
            break;
        case 7:
            l(9, 17, 21, 17); l(9, 17, 11, 24); l(21, 17, 19, 24); l(11, 24, 19, 24);
            l(15, 17, 15, 8); l(15, 13, 8, 8); l(15, 11, 21, 6);
            draw->AddCircleFilled(p(8,8), 2, color); draw->AddCircleFilled(p(21,6), 2, color);
            break;
    }
}

void modalError(const std::string& error) {
    if (error.empty()) return;
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, .65f, .55f, 1));
    ImGui::TextWrapped("%s", error.c_str());
    ImGui::PopStyleColor();
}

}

EditorUI::EditorUI(GLFWwindow* window, const std::filesystem::path& font) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    if (std::filesystem::is_regular_file(font)) {
        ImFontConfig fontConfig;
        const auto monitor = glfwGetPrimaryMonitor();
        float density = 1.0f;
        if (monitor) glfwGetMonitorContentScale(monitor, &density, nullptr);
        fontConfig.RasterizerDensity = std::max(1.0f, density);
        io.FontDefault = io.Fonts->AddFontFromFileTTF(font.string().c_str(), 15.0f, &fontConfig);
        heading_ = io.Fonts->AddFontFromFileTTF(font.string().c_str(), 21.0f, &fontConfig);
    }
    if (!io.FontDefault) io.FontDefault = io.Fonts->AddFontDefault();
    if (!heading_) heading_ = io.FontDefault;
    theme();

    if (!ImGui_ImplGlfw_InitForOpenGL(window, true)) {
        ImGui::DestroyContext();
        throw std::runtime_error("No se pudo iniciar Dear ImGui con GLFW.");
    }
    if (!ImGui_ImplOpenGL3_Init("#version 410 core")) {
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        throw std::runtime_error("No se pudo iniciar Dear ImGui con OpenGL.");
    }
}

EditorUI::~EditorUI() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

void EditorUI::beginFrame() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void EditorUI::endFrame(int width, int height) {
    ImGui::Render();
    if (width < 1 || height < 1) return;
    glViewport(0, 0, width, height);
    glDisable(GL_SCISSOR_TEST);
    glClearColor(.049f, .064f, .055f, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void EditorUI::toolbar(Scene& scene, Cameras& cameras) {
    const ImVec2 p = ImGui::GetCursorScreenPos();
    auto* draw = ImGui::GetWindowDrawList();
    const ImU32 mark = ImGui::GetColorU32(accent);
    draw->AddRectFilled({p.x, p.y}, {p.x + 32, p.y + 32}, ImGui::GetColorU32(active), 8);
    const ImVec2 points[]{{p.x+7,p.y+12}, {p.x+16,p.y+7}, {p.x+25,p.y+12}, {p.x+25,p.y+22},
                          {p.x+16,p.y+27}, {p.x+7,p.y+22}};
    draw->AddPolyline(points, 6, mark, ImDrawFlags_Closed, 1.5f);
    draw->AddLine(points[0], {p.x+16,p.y+17}, mark, 1.5f);
    draw->AddLine(points[2], {p.x+16,p.y+17}, mark, 1.5f);
    draw->AddLine(points[4], {p.x+16,p.y+17}, mark, 1.5f);
    ImGui::Dummy(ImVec2(32, 32));
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    heading(heading_, "RoomCraft");
    ImGui::SameLine(0, 20);
    if (ImGui::Button("Nuevo")) request(ProjectAction::New);
    ImGui::SameLine();
    if (ImGui::Button("Guardar")) request(ProjectAction::Save);
    ImGui::SameLine();
    if (ImGui::Button("Cargar")) request(ProjectAction::Load);

    const float rightEdge = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
    const float available = rightEdge - ImGui::GetItemRectMax().x;
    float toolsWidth = 17.0f + 3.0f * ImGui::GetStyle().ItemSpacing.x;
    for (const char* label : {"Superior", "1.ª persona", "Orbital", "Cuadrícula", "Sombras"}) {
        toolsWidth += ImGui::CalcTextSize(label).x + 2.0f * ImGui::GetStyle().FramePadding.x;
    }
    ImGui::SameLine(0, std::max(12.0f, available - toolsWidth));
    if (toggleButton("Superior", cameras.mode == CameraMode::Top)) cameras.mode = CameraMode::Top;
    ImGui::SetItemTooltip("Vista superior [1]");
    ImGui::SameLine();
    if (toggleButton("1.ª persona", cameras.mode == CameraMode::FirstPerson)) cameras.mode = CameraMode::FirstPerson;
    ImGui::SetItemTooltip("Primera persona [2]");
    ImGui::SameLine();
    if (toggleButton("Orbital", cameras.mode == CameraMode::Orbit)) cameras.mode = CameraMode::Orbit;
    ImGui::SetItemTooltip("Vista orbital [3]");
    ImGui::SameLine(0, 17);
    if (toggleButton("Cuadrícula", scene.room.grid)) scene.room.grid = !scene.room.grid;
    ImGui::SetItemTooltip("Cuadrícula [G]");
    ImGui::SameLine();
    if (toggleButton("Sombras", scene.light.shadows)) scene.light.shadows = !scene.light.shadows;
}

void EditorUI::catalog(Scene& scene, SelectionManager& selection) {
    heading(heading_, "Catálogo");
    ImGui::Separator();
    const ImU32 symbol = ImGui::GetColorU32(accent);
    const ImU32 tint = ImGui::GetColorU32(ImVec4(.16f, .21f, .16f, 1));
    for (std::size_t i = 0; i < furniture.size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        const ImVec2 origin = ImGui::GetCursorScreenPos();
        auto* draw = ImGui::GetWindowDrawList();
        draw->AddRectFilled({origin.x, origin.y+2}, {origin.x+36, origin.y+38}, tint, 7);
        icon(i, draw, {origin.x+3, origin.y+5}, symbol);
        ImGui::Dummy(ImVec2(36, 40));
        ImGui::SameLine(0, 9);
        ImGui::BeginGroup();
        ImGui::TextUnformatted(furniture[i].name);
        ImGui::PushStyleColor(ImGuiCol_Text, muted);
        ImGui::TextUnformatted(furniture[i].category);
        ImGui::PopStyleColor();
        ImGui::EndGroup();
        ImGui::SameLine();
        ImGui::SetCursorPosX(ImGui::GetWindowContentRegionMax().x - 31);
        ImGui::SetCursorScreenPos({ImGui::GetCursorScreenPos().x, origin.y + 5});
        if (ImGui::Button("+", ImVec2(31, 30))) {
            const auto offset = static_cast<float>(scene.objects().size() % 5) * .25f;
            selection.select(scene.add(i, {offset - .5f, .55f}));
        }
        ImGui::SetItemTooltip("Añadir %s", furniture[i].name);
        ImGui::PopID();
        ImGui::Spacing();
    }
}

void EditorUI::roomPanel(Scene& scene, Cameras& cameras) {
    auto size = scene.room.size;
    ImGui::SeparatorText("Dimensiones");
    bool changed = floatField("Ancho (X)", size.x, .05f, Room::minSize.x, Room::maxSize.x, "%.2f m");
    changed |= floatField("Largo (Z)", size.z, .05f, Room::minSize.z, Room::maxSize.z, "%.2f m");
    changed |= floatField("Altura (Y)", size.y, .025f, Room::minSize.y, Room::maxSize.y, "%.2f m");
    if (changed) {
        scene.resize(size);
        cameras.first.constrain(scene.room);
        const glm::vec2 limits(size.x, size.z);
        cameras.top.center = glm::clamp(cameras.top.center, -limits, limits);
    }
    ImGui::Checkbox("Mostrar techo", &scene.room.ceiling);

    ImGui::SeparatorText("Piso");
    ImGui::SetNextItemWidth(-1);
    if (ImGui::BeginCombo("##piso", floorStyles.at(scene.room.floorStyle).name)) {
        for (int style = 0; style < static_cast<int>(floorStyles.size()); ++style) {
            const bool current = style == scene.room.floorStyle;
            if (ImGui::Selectable(floorStyles[style].name, current)) scene.room.floorStyle = style;
            if (current) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    ImGui::SeparatorText("Colores de paredes");
    const char* names[]{"Norte (-Z)", "Este (+X)", "Sur (+Z)", "Oeste (-X)"};
    for (std::size_t i = 0; i < scene.room.wallColors.size(); ++i) {
        ImGui::SetNextItemWidth(105);
        ImGui::ColorEdit3(names[i], glm::value_ptr(scene.room.wallColors[i]),
                          ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoOptions);
    }
}

void EditorUI::objectPanel(Scene& scene, SelectionManager& selection) {
    const ObjectId id = selection.selected();
    const auto* object = scene.find(id);
    if (!object) {
        ImGui::Spacing();
        ImGui::TextDisabled("Selecciona un mueble en la escena.");
        return;
    }
    heading(heading_, furniture.at(object->model).name);
    ImGui::SeparatorText("Transformación");
    auto transform = object->transform;
    const auto half = scene.room.halfSize();
    bool changed = floatField("Posición X", transform.position.x, .02f, -half.x, half.x, "%.2f m");
    changed |= floatField("Posición Z", transform.position.z, .02f, -half.z, half.z, "%.2f m");
    ImGui::TextDisabled("Y = %.2f m (apoyo en piso)", transform.position.y);
    changed |= floatField("Giro Y", transform.yaw, 1.0f, -180, 180, "%.0f°");
    const char* scales[]{"Escala X", "Escala Y", "Escala Z"};
    for (int i = 0; i < 3; ++i) changed |= floatField(scales[i], transform.scale[i], .01f, .15f, 5, "%.2f");
    if (changed) scene.setTransform(id, transform);

    ImGui::SeparatorText("Material");
    auto finish = object->finish;
    ImGui::SetNextItemWidth(128);
    bool materialChanged = ImGui::ColorEdit3("Tinte", glm::value_ptr(finish.tint),
                                             ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoOptions);
    if (ImGui::TreeNode("Acabado")) {
        materialChanged |= floatField("Ambiental", finish.ambient, .01f, 0, 2, "%.2f");
        materialChanged |= floatField("Difuso", finish.diffuse, .01f, 0, 2, "%.2f");
        materialChanged |= floatField("Especular", finish.specular, .01f, 0, 4, "%.2f");
        materialChanged |= floatField("Brillo", finish.gloss, .01f, .1f, 4, "%.2f");
        ImGui::TreePop();
    }
    if (materialChanged) scene.setFinish(id, finish);
    if (ImGui::Button("Duplicar")) selection.select(scene.duplicate(id));
    ImGui::SameLine();
    if (ImGui::Button("Eliminar")) {
        scene.remove(id);
        selection.clear();
    }
}

void EditorUI::lightPanel(PointLight& light) {
    ImGui::SeparatorText("Luz puntual");
    ImGui::Checkbox("Activar luz", &light.enabled);
    ImGui::SameLine();
    ImGui::Checkbox("Sombras", &light.shadows);
    floatField("Posición X", light.position.x, .04f, -25, 25, "%.2f m");
    floatField("Posición Y", light.position.y, .04f, -25, 25, "%.2f m");
    floatField("Posición Z", light.position.z, .04f, -25, 25, "%.2f m");
    floatField("Intensidad", light.intensity, .03f, 0, 30, "%.2f");
    ImGui::ColorEdit3("Color", glm::value_ptr(light.color),
                      ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoOptions);

    ImGui::SeparatorText("Atenuación");
    floatField("Constante", light.attenuation.x, .01f, .01f, 8, "%.2f");
    floatField("Lineal", light.attenuation.y, .01f, 0, 8, "%.2f");
    floatField("Cuadrática", light.attenuation.z, .01f, 0, 8, "%.2f");
    ImGui::SeparatorText("Ambiente");
    ImGui::PushID("ambiente");
    floatField("Intensidad", light.ambient, .01f, 0, 1.5f, "%.2f");
    ImGui::PopID();
}

void EditorUI::inspector(Scene& scene, Cameras& cameras, SelectionManager& selection) {
    heading(heading_, "Inspector");
    const auto selected = selection.selected();
    const bool reveal = selected != 0 && selected != lastSelection_;
    lastSelection_ = selected;
    if (ImGui::BeginTabBar("Propiedades")) {
        if (ImGui::BeginTabItem("Habitación")) {
            roomPanel(scene, cameras);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Objeto", nullptr, reveal ? ImGuiTabItemFlags_SetSelected : 0)) {
            objectPanel(scene, selection);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Luz")) {
            lightPanel(scene.light);
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
}

void EditorUI::status(const Scene& scene, const Cameras& cameras, ObjectId selected) {
    ImGui::PushStyleColor(ImGuiCol_Text, accent);
    ImGui::Text("%.0f FPS", ImGui::GetIO().Framerate);
    ImGui::PopStyleColor();
    ImGui::SameLine(0, 20);
    ImGui::TextDisabled("%zu muebles   /   %s", scene.objects().size(), cameraName(cameras.mode));
    ImGui::SameLine(0, 20);
    if (const auto* obj = scene.find(selected)) {
        const auto& p = obj->transform.position;
        ImGui::Text("%s   X %.2f   Y %.2f   Z %.2f m", furniture.at(obj->model).name, p.x, p.y, p.z);
    } else {
        ImGui::TextDisabled("Sin selección");
    }
    if (ImGui::GetTime() < noticeUntil_) {
        ImGui::SameLine(0, 20);
        ImGui::TextColored(accent, "%s", notice_.c_str());
    }
}

Viewport EditorUI::draw(Scene& scene, Cameras& cameras, SelectionManager& selection, GLuint texture) {
    const auto area = ImGui::GetMainViewport()->WorkSize;
    constexpr float bar = 56, bottom = 32, gap = 8;
    constexpr float left = 217, right = 281;
    const float mainHeight = std::max(1.0f, area.y - bar - bottom - gap * 2);

    placement(0, 0, area.x, bar);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, chrome);
    ImGui::Begin("##barra", nullptr, fixed | ImGuiWindowFlags_NoScrollbar);
    toolbar(scene, cameras);
    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();

    placement(gap, bar + gap, left, mainHeight);
    ImGui::Begin("##catalogo", nullptr, fixed);
    catalog(scene, selection);
    ImGui::End();

    placement(left + 2 * gap, bar + gap, std::max(1.0f, area.x - left - right - 4 * gap), mainHeight);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(9, 10));
    ImGui::Begin("##escena", nullptr, fixed | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::TextColored(accent, "Vista 3D");
    ImGui::SameLine(0, 12);
    ImGui::TextDisabled("%.2f × %.2f × %.2f m", scene.room.size.x, scene.room.size.z, scene.room.size.y);
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const auto remaining = ImGui::GetContentRegionAvail();
    const ImVec2 size{std::max(1.0f, remaining.x), std::max(1.0f, remaining.y - 25)};
    ImGui::Image(static_cast<ImTextureID>(texture), size, ImVec2(0, 1), ImVec2(1, 0));
    const Viewport viewport{{origin.x, origin.y}, {size.x, size.y}, ImGui::IsItemHovered()};
    if (cameras.mode == CameraMode::FirstPerson) {
        ImGui::TextDisabled("WASD: caminar  /  Clic derecho: mirar  /  Esc: liberar");
    } else if (cameras.mode == CameraMode::Top) {
        ImGui::TextDisabled("Arrastra para mover  /  Clic derecho: desplazar  /  Rueda: zoom");
    } else {
        ImGui::TextDisabled("Arrastra para mover  /  Clic derecho: orbitar  /  Rueda: zoom");
    }
    ImGui::End();
    ImGui::PopStyleVar();

    placement(area.x - right - gap, bar + gap, right, mainHeight);
    ImGui::Begin("##inspector", nullptr, fixed);
    inspector(scene, cameras, selection);
    ImGui::End();

    placement(0, area.y - bottom, area.x, bottom);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(15, 8));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, chrome);
    ImGui::Begin("##diagnostico", nullptr, fixed | ImGuiWindowFlags_NoScrollbar);
    status(scene, cameras, selection.selected());
    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
    return viewport;
}

void EditorUI::request(ProjectAction action) {
    if (action == ProjectAction::None) return;
    action_ = action;
    error_.clear();
    openDialog_ = true;
    focusPath_ = true;
    std::string suggested;
    if (action == ProjectAction::Save) {
        suggested = projectPath_.empty() ? "mi_habitacion.json" : projectPath_.u8string();
    }
    std::snprintf(path_.data(), path_.size(), "%s", suggested.c_str());
}

bool EditorUI::projectDialog(Scene& scene, Cameras& cameras, SelectionManager& selection,
                            const std::filesystem::path& demo) {
    if (openDialog_) {
        ImGui::OpenPopup("Proyecto");
        openDialog_ = false;
    }
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(.5f, .5f));
    ImGui::SetNextWindowSize(ImVec2(540, 0), ImGuiCond_Appearing);
    if (!ImGui::BeginPopupModal("Proyecto", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return false;
    bool replaced = false;
    if (action_ == ProjectAction::New) {
        heading(heading_, "Nueva habitación");
        ImGui::TextWrapped("La escena actual se reemplazará por una habitación vacía.");
        if (ImGui::Button("Crear habitación")) {
            scene.clear();
            cameras = Cameras{};
            projectPath_.clear();
            notice_ = "Habitación creada";
            replaced = true;
        }
    } else {
        const bool saving = action_ == ProjectAction::Save;
        heading(heading_, saving ? "Guardar proyecto" : "Cargar proyecto");
        ImGui::TextDisabled("Ruta del archivo JSON");
        if (focusPath_) {
            ImGui::SetKeyboardFocusHere();
            focusPath_ = false;
        }
        ImGui::SetNextItemWidth(-1);
        const bool submit = ImGui::InputText("##ruta", path_.data(), path_.size(),
                                            ImGuiInputTextFlags_EnterReturnsTrue);
        modalError(error_);
        if (!saving && ImGui::Button("Abrir demostración")) {
            try {
                ProjectSerializer::load(demo, scene, cameras);
                projectPath_.clear();
                notice_ = "Demostración cargada";
                replaced = true;
            } catch (const std::exception& error) {
                error_ = error.what();
            }
        }
        if (!saving) ImGui::SameLine();
        if (ImGui::Button(saving ? "Guardar JSON" : "Cargar JSON") || submit) {
            try {
                if (path_.front() == '\0') throw std::runtime_error("Especifica una ruta JSON.");
                auto path = std::filesystem::u8path(path_.data());
                if (saving) {
                    if (path.extension().empty()) path += ".json";
                    ProjectSerializer::save(path, scene, cameras);
                    ImGui::CloseCurrentPopup();
                } else {
                    ProjectSerializer::load(path, scene, cameras);
                    replaced = true;
                }
                projectPath_ = path;
                notice_ = (saving ? "Guardado  /  " : "Cargado  /  ") + path.filename().u8string();
                noticeUntil_ = ImGui::GetTime() + 5.0;
            } catch (const std::exception& error) {
                error_ = error.what();
            }
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancelar") || ImGui::IsKeyPressed(ImGuiKey_Escape, false)) ImGui::CloseCurrentPopup();
    if (replaced) {
        selection.clear();
        noticeUntil_ = ImGui::GetTime() + 5.0;
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
    return replaced;
}

}
